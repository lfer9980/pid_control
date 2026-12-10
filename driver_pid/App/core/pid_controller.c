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
    pid->integral_v = 0.0f;
}

float pid_update(pid_controller_t *pid, float ref_rad_s, float speed_rad_s)
{
    const float ts_s = CONTROL_PERIOD_S;
    const float limit_v = PID_CMD_LIMIT_V;

    pid->error_rad_s = ref_rad_s - speed_rad_s;

    /* Filtered derivative of the measurement; updated even when stopped (I3). */
    const float slope_rad_s2 = (speed_rad_s - pid->speed_prev_rad_s) / ts_s;
    pid->deriv_rad_s2 += ts_s / (PID_DERIV_TAU_S + ts_s) * (slope_rad_s2 - pid->deriv_rad_s2);
    pid->speed_prev_rad_s = speed_rad_s;

    if (ref_rad_s == 0.0f) {
        pid->integral_v = 0.0f;
        pid->cmd_free_v = 0.0f;
        pid->cmd_v = 0.0f;
    } else {
        const float pd_v = PID_KP_V_PER_RAD_S * pid->error_rad_s - PID_KD_V_PER_RAD_S2 * pid->deriv_rad_s2;
        const float inc_v = PID_KI_V_PER_RAD * pid->error_rad_s * ts_s;
        const float act_v = pd_v + pid->integral_v;
        /* Integrate only while it does not push further into saturation. */
        if ((inc_v > 0.0f && act_v < limit_v) || (inc_v < 0.0f && act_v > 0.0f)) {
            pid->integral_v += clampf(inc_v, minf(0.0f, -act_v), maxf(0.0f, limit_v - act_v));
        }
        pid->cmd_free_v = pd_v + pid->integral_v;
        pid->cmd_v = clampf(pid->cmd_free_v, 0.0f, limit_v);
    }
    return pid->cmd_v;
}
