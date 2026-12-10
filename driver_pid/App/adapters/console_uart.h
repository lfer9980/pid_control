/**
 * @file    console_uart.h
 * @brief   USART2 (ST-LINK VCP) console: interrupt-driven RX and TX ring buffers.
 *
 * RX: the ISR only enqueues one byte at a time; a full buffer drops bytes.
 * TX: non-blocking; a message that does not fit is dropped whole (the
 *     control loop never waits on the UART).
 *
 * Context: console_uart_read_byte()/console_uart_write() from the main loop
 * only (single producer / single consumer with the USART2 ISR).
 * Owns HAL_UART_RxCpltCallback, HAL_UART_TxCpltCallback, HAL_UART_ErrorCallback.
 */
#ifndef CONSOLE_UART_H
#define CONSOLE_UART_H

#include <stdbool.h>
#include <stddef.h>
#include "stm32f3xx_hal.h"

/** Arm the 1-byte RX interrupt. */
bool console_uart_init(UART_HandleTypeDef *huart);

/** @return false if no byte is pending. */
bool console_uart_read_byte(char *c);

/** Queue @p len bytes. @return false (nothing queued) if they do not fit. */
bool console_uart_write(const char *data, size_t len);

#endif /* CONSOLE_UART_H */
