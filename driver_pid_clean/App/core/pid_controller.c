/**
 * @file    pid_controller.c
 * @brief   PI-D controller. See pid_controller.h.
 *
 * The statement order mirrors actualizarControl() steps 3 and 4 of the
 * original on purpose; do not reorder (docs/MAPPING.md I3, I5).
 */
#include "pid_controller.h"
#include "app_config.h"

static inline float clampf(float x, float lo, float hi)
{
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static inline float minf(float a, float b) { return (a < b) ? a : b; }
static inline float maxf(float a, float b) { return (a > b) ? a : b; }

void pid_init(pid_controller_t *pid)
{
    *pid = (pid_controller_t){0};
}

void pid_reset_integral(pid_controller_t *pid)
{
    pid->integralV = 0.0f;
}

float pid_update(pid_controller_t *pid, float omegaRef, float omega)
{
    const float dt = PERIODO_MS * 0.001f;
    const float limite = minf(V_MAX, V_FUENTE);

    pid->errorRad = omegaRef - omega;

    /* Filtered derivative of the measurement; updated even when stopped (I3). */
    const float pendiente = (omega - pid->omegaAnterior) / dt;
    pid->derivada += dt / (PID_DERIV_TAU_S + dt) * (pendiente - pid->derivada);
    pid->omegaAnterior = omega;

    if (omegaRef == 0.0f) {
        pid->integralV = 0.0f;
        pid->mandoLibre = 0.0f;
        pid->mandoV = 0.0f;
    } else {
        const float pd = KP * pid->errorRad - KD * pid->derivada;
        const float incremento = KI * pid->errorRad * dt;
        const float actual = pd + pid->integralV;
        /* Integrate only while it does not push further into saturation. */
        if ((incremento > 0.0f && actual < limite) || (incremento < 0.0f && actual > 0.0f)) {
            pid->integralV += clampf(incremento, minf(0.0f, -actual), maxf(0.0f, limite - actual));
        }
        pid->mandoLibre = pd + pid->integralV;
        pid->mandoV = clampf(pid->mandoLibre, 0.0f, limite);
    }
    return pid->mandoV;
}
