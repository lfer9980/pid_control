/**
 * @file    tacho_model.h
 * @brief   Tachometer model: ADC counts -> conditioner volts -> rpm.
 *
 * Volts are conditioner-output volts (the divider in front of PA0 is
 * undone here), so V_CERO / V_CAL do not depend on it.
 * Constants come from app_config.h.
 *
 * Pure C, no state, reentrant. Callable from ISR or main.
 */
#ifndef TACHO_MODEL_H
#define TACHO_MODEL_H

#include <stdint.h>

/**
 * Average of @p n_samples ADC readings, converted to conditioner volts.
 * @param suma  Sum of n_samples raw 12-bit readings.
 * @param n_samples   Number of readings summed (> 0).
 */
float tacho_counts_to_v(uint32_t suma, uint32_t n_samples);

/** Linear two-point calibration, never negative, no upper clamp (MAPPING I6). */
float tacho_v_to_rpm(float voltaje);

#endif /* TACHO_MODEL_H */
