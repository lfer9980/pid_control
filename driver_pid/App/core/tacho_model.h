/**
 * @file    tacho_model.h
 * @brief   Tachometer model: ADC counts -> conditioner volts -> rpm, and
 *          the tachometer-loss detector.
 *
 * Volts are conditioner-output volts (the divider in front of PA0 is
 * undone here), so TACHO_V_ZERO_V / TACHO_V_CAL_V do not depend on it.
 * Constants come from app_config.h.
 *
 * Pure C, reentrant (detector state lives in tacho_loss_t). Main loop.
 */
#ifndef TACHO_MODEL_H
#define TACHO_MODEL_H

#include <stdbool.h>
#include <stdint.h>

/**
 * Average of @p n_samples ADC readings, converted to conditioner volts.
 * @param sum_counts  Sum of n_samples raw 12-bit readings.
 * @param n_samples   Number of readings summed (> 0).
 */
float tacho_counts_to_v(uint32_t sum_counts, uint32_t n_samples);

/** Linear two-point calibration, never negative, no upper clamp (MAPPING I6). */
float tacho_v_to_rpm(float tacho_v);

/** Tachometer-loss detector state (belt off / sensor unplugged, SPEC §6). */
typedef struct {
    uint32_t ticks;  /**< Consecutive control ticks with the loss condition. */
} tacho_loss_t;

/**
 * Call once per control tick with that tick's command and measurement.
 * @return true when cmd_v >= TACHO_LOSS_CMD_FRACTION * limit and
 *         speed_rpm < TACHO_LOSS_SPEED_FRACTION * REF_MAX_RPM have held for
 *         more than TACHO_LOSS_TIME_S. The counter restarts after reporting.
 */
bool tacho_loss_update(tacho_loss_t *loss, float cmd_v, float speed_rpm);

#endif /* TACHO_MODEL_H */
