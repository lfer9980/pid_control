/* SPEC §7.4 conversions: rpm <-> rad/s, ADC counts -> volts -> rpm. */
#include "app_config.h"
#include "tacho_model.h"
#include "test_util.h"
#include "units.h"

int main(void)
{
    /* units */
    CHECK_NEAR(units_rpm_to_rad_s(60.0f), 2.0 * 3.14159265358979, 1e-5);
    CHECK_NEAR(units_rpm_to_rad_s(222.0f), 23.2478, 1e-3);  /* LECCIONES: 222 rpm = 23.25 rad/s */
    CHECK_NEAR(units_rad_s_to_rpm(units_rpm_to_rad_s(150.0f)), 150.0, 1e-4);

    /* counts -> conditioner volts (divider undone) */
    CHECK_NEAR(tacho_counts_to_v(0u, TACHO_ADC_SAMPLES), 0.0, 1e-9);
    CHECK_NEAR(tacho_counts_to_v(4095u * TACHO_ADC_SAMPLES, TACHO_ADC_SAMPLES),
               ADC_VREF_V / TACHO_DIVIDER_GAIN, 1e-5);
    CHECK_NEAR(tacho_counts_to_v(2048u * 4u, 4u), 2048.0 * ADC_VREF_V / 4095.0 / TACHO_DIVIDER_GAIN, 1e-5);

    /* volts -> rpm: two-point calibration, clamp at 0, no upper clamp */
    CHECK_NEAR(tacho_v_to_rpm(TACHO_V_ZERO_V), 0.0, 1e-6);
    CHECK_NEAR(tacho_v_to_rpm(0.0f), 0.0, 1e-6);
    CHECK_NEAR(tacho_v_to_rpm(-1.0f), 0.0, 1e-6);
    CHECK_NEAR(tacho_v_to_rpm(TACHO_V_CAL_V), TACHO_RPM_CAL_RPM, 1e-3);
    CHECK_NEAR(tacho_v_to_rpm((TACHO_V_ZERO_V + TACHO_V_CAL_V) / 2.0f), TACHO_RPM_CAL_RPM / 2.0f, 1e-3);
    CHECK(tacho_v_to_rpm(2.0f * TACHO_V_CAL_V) > TACHO_RPM_CAL_RPM);

    /* End to end: ADC reading that corresponds to V_CAL at the pin -> ~RPM_CAL.
     * Tolerance = one ADC count in rpm (~0.07 rpm with nominal values). */
    const float pin_v = TACHO_V_CAL_V * TACHO_DIVIDER_GAIN;
    const unsigned counts = (unsigned)(pin_v / ADC_VREF_V * ADC_FULL_SCALE_COUNTS + 0.5f);
    const double rpm_per_count = ADC_VREF_V / ADC_FULL_SCALE_COUNTS / TACHO_DIVIDER_GAIN
                                 * TACHO_RPM_CAL_RPM / (TACHO_V_CAL_V - TACHO_V_ZERO_V);
    CHECK(pin_v < 3.0f);  /* SPEC §8.3: PA0 stays below 3.0 V at the calibration point */
    CHECK_NEAR(tacho_v_to_rpm(tacho_counts_to_v(counts * TACHO_ADC_SAMPLES, TACHO_ADC_SAMPLES)),
               TACHO_RPM_CAL_RPM, rpm_per_count);

    return TEST_SUMMARY("test_conversions");
}
