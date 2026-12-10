/**
 * @file    tacho_adc.h
 * @brief   Tachometer acquisition on ADC1_IN1 (PA0): averaged conditioner volts.
 *
 * Polls TACHO_ADC_SAMPLES single conversions (~22 us in total) and converts
 * them with tacho_counts_to_v() (divider undone). No control logic.
 *
 * Context: main loop only (blocking poll, uses HAL_GetTick for timeouts).
 * Not reentrant (single ADC instance).
 */
#ifndef TACHO_ADC_H
#define TACHO_ADC_H

#include <stdbool.h>
#include "stm32f3xx_hal.h"

/** Run the ADC self-calibration. Call once, before the first read. */
bool tacho_adc_init(ADC_HandleTypeDef *hadc);

/** @param tacho_v  Conditioner-output volts, written only on success. */
bool tacho_adc_read_v(float *tacho_v);

#endif /* TACHO_ADC_H */
