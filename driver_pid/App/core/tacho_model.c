/**
 * @file    tacho_model.c
 * @brief   Tachometer model. See tacho_model.h.
 */
#include "tacho_model.h"
#include "app_config.h"

float tacho_counts_to_v(uint32_t sum_counts, uint32_t n_samples)
{
    const float pin_v = (float)sum_counts * ADC_VREF_V / ((float)n_samples * ADC_FULL_SCALE_COUNTS);
    return pin_v / TACHO_DIVIDER_GAIN;
}

float tacho_v_to_rpm(float tacho_v)
{
    const float above_zero_v = tacho_v - TACHO_V_ZERO_V;
    return (above_zero_v > 0.0f ? above_zero_v : 0.0f) * TACHO_RPM_CAL_RPM / (TACHO_V_CAL_V - TACHO_V_ZERO_V);
}

bool tacho_loss_update(tacho_loss_t *loss, float cmd_v, float speed_rpm)
{
    const uint32_t limit_ticks = (uint32_t)(TACHO_LOSS_TIME_S / CONTROL_PERIOD_S + 0.5f);
    if (cmd_v >= TACHO_LOSS_CMD_FRACTION * PID_CMD_LIMIT_V &&
        speed_rpm < TACHO_LOSS_SPEED_FRACTION * REF_MAX_RPM) {
        loss->ticks++;
    } else {
        loss->ticks = 0u;
    }
    if (loss->ticks > limit_ticks) {
        loss->ticks = 0u;
        return true;
    }
    return false;
}
