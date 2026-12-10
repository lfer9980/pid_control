/**
 * @file    pid_controller.h
 * @brief   PI-D speed controller: derivative on the filtered measurement,
 *          conditional integration as anti-windup, output saturation.
 *
 * Units: speeds in rad/s, output in volts. Gains, Ts and limits come from
 * app_config.h. Hardware conversions (ADC, duty cycle) live outside.
 *
 * Behaviour is an exact equivalent of actualizarControl() in
 * reference/arduino/pid_motor.ino (checked by tests/test_pid.c).
 *
 * Context: main loop (one control tick every PERIODO_MS).
 * Reentrant per instance: all state is in pid_controller_t.
 */
#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

typedef struct {
    /* State (same names as the original globals) */
    float omegaAnterior;  /**< rad/s. Measurement of the previous tick. */
    float derivada;       /**< rad/s^2. Filtered derivative of the measurement. */
    float integralV;      /**< V. Integral term. */
    /* Last outputs (kept for the status report) */
    float errorRad;       /**< rad/s. Reference - measurement. */
    float mandoLibre;     /**< V. Unsaturated command. */
    float mandoV;         /**< V. Saturated command in [0, min(V_MAX, V_FUENTE)]. */
} pid_controller_t;

/** Zero every field (same initial state as the original globals). */
void pid_init(pid_controller_t *pid);

/**
 * Run one control tick.
 * @param omegaRef    Reference; exactly 0 means "motor off" (integral reset, cmd 0).
 * @param omega  Measured speed.
 * @return mandoV, the saturated voltage command.
 */
float pid_update(pid_controller_t *pid, float omegaRef, float omega);

/** Clear the integral (immediate stop when the console receives 0). */
void pid_reset_integral(pid_controller_t *pid);

#endif /* PID_CONTROLLER_H */
