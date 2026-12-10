/**
 * @file    app.c
 * @brief   Application orchestration. See app.h.
 *
 * Replaces setup()/loop() of the original (docs/MAPPING.md §3). Same order
 * per loop pass: console first, then control, then report (I16).
 */
#include "app.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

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
    tacho_loss_t tacho_loss;
    float ref_rpm;
    float tacho_v;       /* last reading, for the report */
    float speed_rpm;     /* last reading, for the report */
    uint32_t last_report_ms;
    bool halted;         /* start-up check failed: motor stays off forever */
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

/* Timer kernel clock of an APB1 timer: x2 when the APB1 prescaler is not 1 (RM0364 §8.2.10). */
static uint32_t apb1_timer_clock_hz(void)
{
    const uint32_t pclk1_hz = HAL_RCC_GetPCLK1Freq();
    return ((RCC->CFGR & RCC_CFGR_PPRE1) == RCC_CFGR_PPRE1_DIV1) ? pclk1_hz : 2u * pclk1_hz;
}

static uint32_t timer_rate_hz(const TIM_HandleTypeDef *htim)
{
    return apb1_timer_clock_hz() / ((htim->Instance->PSC + 1u) * (htim->Instance->ARR + 1u));
}

/* The PID assumes Ts = CONTROL_PERIOD_S: refuse to run if TIM6 does not match it. */
static bool timing_is_valid(const TIM_HandleTypeDef *pwm_tim)
{
    const uint32_t control_rate_hz = (uint32_t)(1.0f / CONTROL_PERIOD_S + 0.5f);
    const uint32_t tick_hz = timer_rate_hz(s_tick_tim);
    const uint32_t pwm_hz = timer_rate_hz(pwm_tim);
    return tick_hz == control_rate_hz && pwm_hz > 0u && pwm_hz <= MOTOR_PWM_MAX_FREQ_HZ;
}

static void stop_motor(void)
{
    s_app.ref_rpm = 0.0f;
    pid_reset_integral(&s_app.pid);
    motor_pwm_force_off();
}

void app_init(ADC_HandleTypeDef *tacho_adc, TIM_HandleTypeDef *pwm_tim,
              TIM_HandleTypeDef *tick_tim, UART_HandleTypeDef *console_uart)
{
    s_app = (app_t){0};
    pid_init(&s_app.pid);
    command_parser_init(&s_app.parser);
    s_tick_tim = tick_tim;

    /* Safe state first: CCR = 0 before the channel drives the pin. */
    const bool pwm_ok = motor_pwm_init(pwm_tim, MOTOR_PWM_CHANNEL);
    const bool console_ok = console_uart_init(console_uart);

    if (!pwm_ok || !console_ok || !timing_is_valid(pwm_tim) || !tacho_adc_init(tacho_adc)) {
        motor_pwm_force_off();
        s_app.halted = true;
        console_printf(STR_FAULT_INIT);
        return;
    }

    console_printf(STR_READY_FMT, (double)REF_MAX_RPM);
    s_app.last_report_ms = HAL_GetTick();
    if (HAL_TIM_Base_Start_IT(s_tick_tim) != HAL_OK) {
        s_app.halted = true;
        console_printf(STR_FAULT_INIT);
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == s_tick_tim) {
        s_tick_pending = true;
    }
}

static void handle_console(void)
{
    char c;
    float ref_rpm;
    while (console_uart_read_byte(&c)) {
        switch (command_parser_feed(&s_app.parser, c, &ref_rpm)) {
        case CMD_VALID:
            s_app.ref_rpm = ref_rpm;
            if (ref_rpm == 0.0f) {
                stop_motor();  /* immediate stop, without waiting for the tick (I1) */
            }
            console_printf(STR_REF_ACCEPTED_FMT, (double)ref_rpm);
            break;
        case CMD_INVALID:
            console_printf(STR_REF_INVALID);
            break;
        case CMD_NONE:
            break;
        }
    }
}

static void control_tick(void)
{
    if (!tacho_adc_read_v(&s_app.tacho_v)) {
        if (s_app.ref_rpm != 0.0f) {
            console_printf(STR_FAULT_ADC);  /* once per run, not every tick */
        }
        stop_motor();
        return;
    }
    s_app.speed_rpm = tacho_v_to_rpm(s_app.tacho_v);

    const float cmd_v = pid_update(&s_app.pid, units_rpm_to_rad_s(s_app.ref_rpm),
                                   units_rpm_to_rad_s(s_app.speed_rpm));

    if (tacho_loss_update(&s_app.tacho_loss, cmd_v, s_app.speed_rpm)) {
        stop_motor();
        console_printf(STR_FAULT_TACHO);
        return;
    }
    motor_pwm_set_v(cmd_v);
}

static void report(void)
{
    const uint32_t ccr_counts = motor_pwm_ccr_counts();
    const float duty_pct = 100.0f * (float)ccr_counts / (float)motor_pwm_period_counts();
    console_printf(STR_REPORT_FMT, (double)s_app.ref_rpm, (double)s_app.tacho_v,
                   (double)s_app.speed_rpm, (double)s_app.pid.error_rad_s,
                   (double)s_app.pid.cmd_free_v, (double)s_app.pid.cmd_v,
                   (double)duty_pct, ccr_counts);
}

void app_loop(void)
{
    if (s_app.halted) {
        return;
    }
    handle_console();

    if (s_tick_pending) {
        s_tick_pending = false;
        control_tick();
    }

    const uint32_t now_ms = HAL_GetTick();
    if (now_ms - s_app.last_report_ms >= REPORT_PERIOD_MS) {
        s_app.last_report_ms = now_ms;
        report();
    }
}
