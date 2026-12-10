/**
 * @file    console_uart.c
 * @brief   Console UART adapter. See console_uart.h.
 *
 * Ring indices are free-running uint32_t (wrap is harmless with power-of-2
 * sizes); each index has exactly one writer: the main loop or the ISR.
 */
#include "console_uart.h"
#include "app_config.h"

#define RX_MASK (CONSOLE_RX_BUF_BYTES - 1u)
#define TX_MASK (CONSOLE_TX_BUF_BYTES - 1u)
_Static_assert((CONSOLE_RX_BUF_BYTES & RX_MASK) == 0u, "RX size must be a power of 2");
_Static_assert((CONSOLE_TX_BUF_BYTES & TX_MASK) == 0u, "TX size must be a power of 2");

static UART_HandleTypeDef *s_huart;

static uint8_t s_rx_byte;
static uint8_t s_rx_buf[CONSOLE_RX_BUF_BYTES];
static volatile uint32_t s_rx_head;  /* written by ISR */
static volatile uint32_t s_rx_tail;  /* written by main */

static uint8_t s_tx_buf[CONSOLE_TX_BUF_BYTES];
static volatile uint32_t s_tx_head;      /* written by main */
static volatile uint32_t s_tx_tail;      /* written by ISR (and main inside tx_kick, IRQs masked) */
static volatile uint16_t s_tx_in_flight; /* bytes handed to HAL, 0 = idle */

bool console_uart_init(UART_HandleTypeDef *huart)
{
    s_huart = huart;
    return HAL_UART_Receive_IT(s_huart, &s_rx_byte, 1u) == HAL_OK;
}

bool console_uart_read_byte(char *c)
{
    const uint32_t tail = s_rx_tail;
    if (tail == s_rx_head) {
        return false;
    }
    *c = (char)s_rx_buf[tail & RX_MASK];
    s_rx_tail = tail + 1u;
    return true;
}

/* Start sending the next contiguous chunk. Caller: ISR, or main with IRQs masked. */
static void tx_kick(void)
{
    const uint32_t tail = s_tx_tail;
    const uint32_t pending = s_tx_head - tail;
    if (s_tx_in_flight != 0u || pending == 0u) {
        return;
    }
    const uint32_t to_end = CONSOLE_TX_BUF_BYTES - (tail & TX_MASK);
    const uint16_t chunk = (uint16_t)(pending < to_end ? pending : to_end);
    if (HAL_UART_Transmit_IT(s_huart, &s_tx_buf[tail & TX_MASK], chunk) == HAL_OK) {
        s_tx_in_flight = chunk;
    }
}

bool console_uart_write(const char *data, size_t len)
{
    const uint32_t head = s_tx_head;
    if (len > CONSOLE_TX_BUF_BYTES - (head - s_tx_tail)) {
        return false;
    }
    for (size_t i = 0u; i < len; i++) {
        s_tx_buf[(head + i) & TX_MASK] = (uint8_t)data[i];
    }
    s_tx_head = head + (uint32_t)len;

    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    tx_kick();
    __set_PRIMASK(primask);
    return true;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != s_huart) {
        return;
    }
    const uint32_t head = s_rx_head;
    if (head - s_rx_tail < CONSOLE_RX_BUF_BYTES) {  /* full: drop the byte */
        s_rx_buf[head & RX_MASK] = s_rx_byte;
        s_rx_head = head + 1u;
    }
    (void)HAL_UART_Receive_IT(s_huart, &s_rx_byte, 1u);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != s_huart) {
        return;
    }
    s_tx_tail += s_tx_in_flight;
    s_tx_in_flight = 0u;
    tx_kick();
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart != s_huart) {
        return;
    }
    /* Overrun/framing errors abort reception in HAL: re-arm it. */
    if (huart->RxState == HAL_UART_STATE_READY) {
        (void)HAL_UART_Receive_IT(s_huart, &s_rx_byte, 1u);
    }
}
