/**
 * @file    motor_pwm.c
 * @brief   Motor PWM adapter. See motor_pwm.h.
 */
#include "motor_pwm.h"
#include "app_config.h"

static TIM_HandleTypeDef *s_htim;
static uint32_t s_channel;

uint32_t motor_pwm_period_counts(void)
{
    return __HAL_TIM_GET_AUTORELOAD(s_htim) + 1u;
}

uint32_t motor_pwm_ccr_counts(void)
{
    return __HAL_TIM_GET_COMPARE(s_htim, s_channel);
}

bool motor_pwm_init(TIM_HandleTypeDef *htim, uint32_t channel)
{
    s_htim = htim;
    s_channel = channel;
    __HAL_TIM_SET_COMPARE(s_htim, s_channel, 0u);
    return HAL_TIM_PWM_Start(s_htim, s_channel) == HAL_OK;
}

void motor_pwm_set_v(float cmd_v)
{
    const uint32_t period_counts = motor_pwm_period_counts();
    uint32_t ccr_counts = 0u;
    if (cmd_v > 0.0f) {  /* false for NaN too */
        const float counts = cmd_v / MOTOR_SUPPLY_V * (float)period_counts + 0.5f;
        ccr_counts = (counts >= (float)period_counts) ? period_counts : (uint32_t)counts;
    }
    __HAL_TIM_SET_COMPARE(s_htim, s_channel, ccr_counts);
}

void motor_pwm_force_off(void)
{
    /* CCR preload is off (.ioc), so the compare takes effect immediately. */
    __HAL_TIM_SET_COMPARE(s_htim, s_channel, 0u);
}
