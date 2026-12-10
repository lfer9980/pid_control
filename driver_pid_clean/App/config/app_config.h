/**
 * @file    app_config.h
 * @brief   Every constant of the application. Names follow the original
 *          reference/arduino/pid_motor.ino; the unit of each value is in
 *          its comment.
 *
 * Origin tags: [measured], [calculated], [datasheet], [bench-tuned], [design].
 * Calibration values carry "TODO: remeasure": they change with the divider
 * and with the 3.3 V ADC (see DECISIONES.md §2).
 *
 * Context: header only, no state. Safe to include from core/ (pure C).
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---------------------------------------------------------------------------
 * Same constants as the original, same names.
 * ------------------------------------------------------------------------- */
#define V_ADC     3.3f    /**< V. [datasheet, nominal] ADC reference = VDDA (was 4.91 V on the Mega). TODO: remeasure. */
#define V_CERO    0.007f  /**< V. [measured on Mega] Conditioner output, shaft stopped. TODO: remeasure. */
#define V_CAL     3.6f    /**< V. [measured on Mega] Conditioner output at RPM_CAL. TODO: remeasure. */
#define RPM_CAL   222.0f  /**< rpm. [measured on Mega] Reference-tachometer reading paired with V_CAL. TODO: remeasure. */
#define RPM_MAX   222.0f  /**< rpm. [design] Max accepted reference (the original used RPM_MAX = RPM_CAL). */

#define V_FUENTE  26.0f   /**< V. [measured] Motor supply; duty = mandoV / V_FUENTE. */
#define V_MAX     24.0f   /**< V. [design] Ceiling of the average voltage command. */
#define KP        0.0618f /**< V/(rad/s). [bench-tuned] DO NOT CHANGE (docs/LECCIONES.md §2). */
#define KI        1.3720f /**< V/rad. [bench-tuned] DO NOT CHANGE. */
#define KD        0.0081f /**< V·s²/rad. [bench-tuned] DO NOT CHANGE. */
#define PERIODO_MS 20u    /**< ms. [design] Control period; must match TIM6 (50 Hz). */

/* ---------------------------------------------------------------------------
 * Literals of the original, now named (no name existed in the .ino).
 * ------------------------------------------------------------------------- */
#define PID_DERIV_TAU_S       0.08f    /**< s. [bench-tuned] D-term filter constant (literal 0.08f in the original). DO NOT CHANGE. */
#define TACHO_ADC_SAMPLES     8u       /**< samples. [design] Averaged per tick (same as the original). */
#define ADC_FULL_SCALE_COUNTS 4095.0f  /**< counts. [datasheet] 12-bit ADC (the Mega used 1023). */
#define CMD_LINE_MAX_CHARS    19u      /**< chars. [design] Longest command line (original buffer linea[20]). */
#define REPORT_PERIOD_MS      250u     /**< ms. [design] Status report period (same as the original). */

/* ---------------------------------------------------------------------------
 * New for the STM32 port (no equivalent in the original).
 * ------------------------------------------------------------------------- */
#define TACHO_DIVIDER_GAIN    (10.0f / (22.0f + 10.0f)) /**< ratio. [design, nominal] R20 22k series / R21 10k to GND: a saturated TL082 (+12 V) gives < 3.75 V at PA0, no clamp needed. TODO: remeasure resistors. */
#define CONSOLE_RX_BUF_BYTES  64u      /**< bytes. [design] Power of 2; same as the Arduino Serial RX buffer. */
#define CONSOLE_TX_BUF_BYTES  512u     /**< bytes. [design] Power of 2; ~3 reports in flight. */
#define TACHO_ADC_TIMEOUT_MS  2u       /**< ms. [design] Per conversion; one takes ~2.7 us. */

#endif /* APP_CONFIG_H */
