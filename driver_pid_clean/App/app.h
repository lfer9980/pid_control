/**
 * @file    app.h
 * @brief   Application orchestration: the only module that knows both the
 *          pure core and the HAL adapters.
 *
 * Context: app_init() once from main (USER CODE 2), app_loop() from the
 * main while(1). The TIM6 ISR only raises the control-tick flag.
 */
#ifndef APP_H
#define APP_H

#include "stm32f3xx_hal.h"

/** Safe start: PWM off first, then console, ADC calibration, tick timer. Calls Error_Handler() on HAL failure. */
void app_init(ADC_HandleTypeDef *tacho_adc, TIM_HandleTypeDef *pwm_tim,
              TIM_HandleTypeDef *tick_tim, UART_HandleTypeDef *console_uart);

/** Cooperative scheduler: console, then control tick (50 Hz), then report (4 Hz). */
void app_loop(void);

#endif /* APP_H */
