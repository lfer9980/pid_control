/**
 * @file    motor_pwm.h
 * @brief   Voltage command -> TIM3_CH2 (PC7) duty cycle, and the safe state.
 *
 * The BJT stage inverts (pin HIGH = motor OFF). The inversion is done ONLY
 * by the channel polarity (LOW, set in the .ioc): CCR = 0 keeps the pin HIGH
 * (RM0364 §19.3.10), so no software inversion exists anywhere.
 * Before the channel is enabled the timer leaves the pin Hi-Z (RM0364
 * Table 73) and the 10 kOhm pull-up on PC7 holds the motor off.
 *
 * Context: main loop. motor_pwm_force_off() is also ISR-safe (register writes only).
 */
#ifndef MOTOR_PWM_H
#define MOTOR_PWM_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f3xx_hal.h"

/** Set CCR = 0, then enable the channel. */
bool motor_pwm_init(TIM_HandleTypeDef *htim, uint32_t channel);

/** duty = cmd_v / MOTOR_SUPPLY_V, CCR rounded half-up and clamped. NaN or <= 0 -> off. */
void motor_pwm_set_v(float cmd_v);

/** CCR = 0, effective immediately (CCR preload disabled in the .ioc). */
void motor_pwm_force_off(void);

uint32_t motor_pwm_ccr_counts(void);
uint32_t motor_pwm_period_counts(void);  /**< ARR + 1. */

#endif /* MOTOR_PWM_H */
