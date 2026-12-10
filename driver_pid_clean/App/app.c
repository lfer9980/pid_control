/**
 * @file    app.c
 * @brief   Application orchestration. See app.h.
 *
 * Direct port of setup()/loop() from reference/arduino/pid_motor.ino:
 * same order per loop pass (console, then control, then report), same
 * messages, same immediate stop on 0. Ts comes from TIM6 instead of millis().
 */
#include "app.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

#include "main.h"
#include "app_config.h"
#include "app_strings.h"
#include "command_parser.h"
#include "console_uart.h"
#include "motor_pwm.h"
#include "pid_controller.h"
#include "tacho_adc.h"
#include "tacho_model.h"
#include "units.h"

#define MOTOR_PWM_CHANNEL TIM_CHANNEL_2  /* PC7 = TIM3_CH2 (docs/IOC_CONFIG.md) */

typedef struct {
    pid_controller_t pid;
    command_parser_t parser;
    float refRPM;            /* rpm */
    float voltaje;           /* V, conditioner output; last reading, for the report */
    float rpm;               /* rpm; last reading, for the report */
    uint32_t ultimoReporte;  /* ms */
} app_t;

static app_t s_app;
static TIM_HandleTypeDef *s_tick_tim;
static volatile bool s_tick_pending;  /* set by TIM6 ISR, cleared by main */

static void console_printf(const char *fmt, ...)
{
    char line[160];
    va_list args;
    va_start(args, fmt);
    const int len = vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    if (len > 0) {
        (void)console_uart_write(line, (size_t)len < sizeof line ? (size_t)len : sizeof line - 1u);
    }
}

void app_init(ADC_HandleTypeDef *tacho_adc, TIM_HandleTypeDef *pwm_tim,
              TIM_HandleTypeDef *tick_tim, UART_HandleTypeDef *console_uart)
{
    s_app = (app_t){0};
    pid_init(&s_app.pid);
    command_parser_init(&s_app.parser);
    s_tick_tim = tick_tim;

    /* Safe state first: CCR = 0 before the channel drives the pin. */
    if (!motor_pwm_init(pwm_tim, MOTOR_PWM_CHANNEL) ||
        !console_uart_init(console_uart) ||
        !tacho_adc_init(tacho_adc)) {
        Error_Handler();
    }

    console_printf(STR_READY_FMT, (double)RPM_MAX);
    s_app.ultimoReporte = HAL_GetTick();
    if (HAL_TIM_Base_Start_IT(s_tick_tim) != HAL_OK) {
        Error_Handler();
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == s_tick_tim) {
        s_tick_pending = true;
    }
}

/* leerConsola() */
static void leerConsola(void)
{
    char c;
    float valor;
    while (console_uart_read_byte(&c)) {
        switch (command_parser_feed(&s_app.parser, c, &valor)) {
        case CMD_VALID:
            s_app.refRPM = valor;
            if (s_app.refRPM == 0.0f) {
                pid_reset_integral(&s_app.pid);
                motor_pwm_force_off();  /* immediate stop, without waiting for the tick */
            }
            console_printf(STR_REF_ACCEPTED_FMT, (double)s_app.refRPM);
            break;
        case CMD_INVALID:
            console_printf(STR_REF_INVALID);
            break;
        case CMD_NONE:
            break;
        }
    }
}

/* actualizarControl() */
static void actualizarControl(void)
{
    if (!tacho_adc_read_v(&s_app.voltaje)) {
        motor_pwm_force_off();  /* no valid measurement this tick */
        return;
    }
    s_app.rpm = tacho_v_to_rpm(s_app.voltaje);

    /* The PID works in rad/s and returns volts, as in the original. */
    const float mandoV = pid_update(&s_app.pid, s_app.refRPM * rpmARad, s_app.rpm * rpmARad);
    motor_pwm_set_v(mandoV);
}

static void report(void)
{
    const uint32_t pwmMotor = motor_pwm_ccr_counts();
    const float duty_pct = 100.0f * (float)pwmMotor / (float)motor_pwm_period_counts();
    console_printf(STR_REPORT_FMT, (double)s_app.refRPM, (double)s_app.voltaje,
                   (double)s_app.rpm, (double)s_app.pid.errorRad,
                   (double)s_app.pid.mandoLibre, (double)s_app.pid.mandoV,
                   (double)duty_pct, pwmMotor);
}

/* loop() */
void app_loop(void)
{
    leerConsola();

    if (s_tick_pending) {
        s_tick_pending = false;
        actualizarControl();
    }

    const uint32_t now_ms = HAL_GetTick();
    if (now_ms - s_app.ultimoReporte >= REPORT_PERIOD_MS) {
        s_app.ultimoReporte = now_ms;
        report();
    }
}
