/**
 * @file    app_config.h
 * @brief   Every tunable constant of the application, in physical units.
 *
 * Each value states its origin: [measured], [calculated], [datasheet],
 * [bench-tuned] or [design]. Calibration values carry "TODO: remeasure"
 * until they are measured on the STM32 bench (they change with the
 * divider and with the 3.3 V ADC). See docs/SPEC.md §5 and docs/MAPPING.md.
 *
 * Context: header only, no state. Safe to include from core/ (pure C).
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---------------------------------------------------------------------------
 * PI-D controller. DO NOT CHANGE: bench-tuned on the original rig; the pole
 * analysis in docs/LECCIONES.md §2 depends on these exact values.
 * ------------------------------------------------------------------------- */
#define PID_KP_V_PER_RAD_S   0.0618f  /**< [bench-tuned] V per rad/s of error. */
#define PID_KI_V_PER_RAD     1.3720f  /**< [bench-tuned] V per rad of integrated error. */
#define PID_KD_V_PER_RAD_S2  0.0081f  /**< [bench-tuned] V per rad/s^2 of measured acceleration. */
#define PID_DERIV_TAU_S      0.08f    /**< [bench-tuned] Low-pass time constant of the D term. */
#define CONTROL_PERIOD_S     0.020f   /**< [design] Ts; must match TIM6 (50 Hz). */

/* ---------------------------------------------------------------------------
 * Actuator limits.
 * ------------------------------------------------------------------------- */
#define MOTOR_SUPPLY_V       26.0f    /**< [measured] Supply feeding the motor; duty = cmd_v / this. */
#define PID_CMD_MAX_V        24.0f    /**< [design] Ceiling of the average voltage command. */
/** Effective saturation: min(PID_CMD_MAX_V, MOTOR_SUPPLY_V). */
#define PID_CMD_LIMIT_V \
    ((PID_CMD_MAX_V) < (MOTOR_SUPPLY_V) ? (PID_CMD_MAX_V) : (MOTOR_SUPPLY_V))

/* ---------------------------------------------------------------------------
 * Tachometer acquisition and calibration (docs/SPEC.md §5).
 * TACHO_V_* are conditioner-output volts (BEFORE the divider), so the
 * calibration does not depend on the resistor values.
 * ------------------------------------------------------------------------- */
#define ADC_VREF_V            3.3f     /**< [datasheet, nominal] VDDA. TODO: remeasure. */
#define ADC_FULL_SCALE_COUNTS 4095.0f  /**< [datasheet] 12-bit ADC, ST convention (counts * VREF / 4095). */
#define TACHO_ADC_SAMPLES     8u       /**< [design] Samples averaged per control tick (same as original). */
#define TACHO_DIVIDER_GAIN    (10.0f / (22.0f + 10.0f)) /**< [design, nominal] R20 22k series / R21 10k to GND: a saturated TL082 (+12 V) gives < 3.75 V at PA0, no clamp needed. TODO: remeasure resistors. */
#define TACHO_V_ZERO_V        0.007f   /**< [measured on Mega] Output with shaft stopped. TODO: remeasure. */
#define TACHO_V_CAL_V         3.6f     /**< [measured on Mega] Output at TACHO_RPM_CAL_RPM. TODO: remeasure. */
#define TACHO_RPM_CAL_RPM     222.0f   /**< [measured on Mega] Reference-tachometer reading paired with TACHO_V_CAL_V. TODO: remeasure. */

/* Tachometer-loss detector (SPEC §6): new safety layer, does not touch the PID. */
#define TACHO_LOSS_CMD_FRACTION   0.8f  /**< [design] cmd_v >= this * PID_CMD_LIMIT_V ... */
#define TACHO_LOSS_SPEED_FRACTION 0.05f /**< [design] ... while speed < this * REF_MAX_RPM ... */
#define TACHO_LOSS_TIME_S         2.0f  /**< [design] ... for longer than this -> fault. */

/* ---------------------------------------------------------------------------
 * Timing sanity limits checked at start-up (motor stays off if violated).
 * ------------------------------------------------------------------------- */
#define MOTOR_PWM_MAX_FREQ_HZ 2000u   /**< [design] Slow gate charge through the 10k pull-up (LECCIONES §4). */

/* ---------------------------------------------------------------------------
 * Console.
 * ------------------------------------------------------------------------- */
#define REF_MAX_RPM          222.0f   /**< [design] Max accepted reference; decoupled from TACHO_RPM_CAL_RPM. */
#define CMD_LINE_MAX_CHARS   19u      /**< [design] Longest accepted command line (original buffer was 20). */
#define REPORT_PERIOD_MS     250u     /**< [design] Status report period. */
#define CONSOLE_RX_BUF_BYTES 64u      /**< [design] Power of 2. Same as the Arduino Serial RX buffer. */
#define CONSOLE_TX_BUF_BYTES 512u     /**< [design] Power of 2. ~3 reports (~140 B each) in flight. */

/* ---------------------------------------------------------------------------
 * Hardware adapters.
 * ------------------------------------------------------------------------- */
#define TACHO_ADC_TIMEOUT_MS 2u       /**< [design] Per conversion; one takes ~2.7 us (194 cycles @ 72 MHz). */

#endif /* APP_CONFIG_H */
