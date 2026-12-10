/**
 * @file    tacho_adc.c
 * @brief   Tachometer ADC adapter. See tacho_adc.h.
 */
#include "tacho_adc.h"
#include "app_config.h"
#include "tacho_model.h"

static ADC_HandleTypeDef *s_hadc;

bool tacho_adc_init(ADC_HandleTypeDef *hadc)
{
    s_hadc = hadc;
    /* Must run with the ADC disabled, i.e. right after MX_ADC1_Init(). */
    return HAL_ADCEx_Calibration_Start(s_hadc, ADC_SINGLE_ENDED) == HAL_OK;
}

bool tacho_adc_read_v(float *tacho_v)
{
    uint32_t sum_counts = 0u;
    for (uint32_t i = 0u; i < TACHO_ADC_SAMPLES; i++) {
        if (HAL_ADC_Start(s_hadc) != HAL_OK ||
            HAL_ADC_PollForConversion(s_hadc, TACHO_ADC_TIMEOUT_MS) != HAL_OK) {
            (void)HAL_ADC_Stop(s_hadc);
            return false;
        }
        sum_counts += HAL_ADC_GetValue(s_hadc);
    }
    *tacho_v = tacho_counts_to_v(sum_counts, TACHO_ADC_SAMPLES);
    return true;
}
