/**
 * @file    tacho_model.c
 * @brief   Tachometer model. See tacho_model.h.
 */
#include "tacho_model.h"
#include "app_config.h"

float tacho_counts_to_v(uint32_t suma, uint32_t n_samples)
{
    const float pin_v = (float)suma * V_ADC / ((float)n_samples * ADC_FULL_SCALE_COUNTS);
    return pin_v / TACHO_DIVIDER_GAIN;
}

float tacho_v_to_rpm(float voltaje)
{
    const float above_zero_v = voltaje - V_CERO;
    return (above_zero_v > 0.0f ? above_zero_v : 0.0f) * RPM_CAL / (V_CAL - V_CERO);
}
