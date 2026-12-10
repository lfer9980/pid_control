/*
 * SPEC §7.1 PID equivalence against the transcribed original, and
 * SPEC §7.2 anti-windup.
 */
#include "app_config.h"
#include "pid_controller.h"
#include "reference_pid.h"
#include "test_util.h"
#include "units.h"

#define DT_S 0.02f
#define EQUIV_TOL_V 1e-4

/* ---- Simple closed-loop plant so sequences look like the bench ---------- */
/* First-order motor + sensor, 244 rpm at 26 V (model, LECCIONES §1), tau 0.5 s,
 * plus deterministic pseudo-random measurement noise. */
static float g_plant_rpm;
static float g_noise_rpm;
static unsigned g_lcg;

static void plant_reset(float noise_rpm)
{
    g_plant_rpm = 0.0f;
    g_noise_rpm = noise_rpm;
    g_lcg = 12345u;
}

static float plant_measure(float cmd_v)
{
    g_plant_rpm += DT_S / 0.5f * (cmd_v / 26.0f * 244.0f - g_plant_rpm);
    g_lcg = g_lcg * 1103515245u + 12345u;
    const float noise = g_noise_rpm * ((float)((g_lcg >> 16) & 0x7FFFu) / 16383.5f - 1.0f);
    const float meas = g_plant_rpm + noise;
    return meas > 0.0f ? meas : 0.0f;
}

/* ---- Scenarios: reference and measurement per step ---------------------- */
typedef float (*ref_fn_t)(int k);
typedef float (*meas_fn_t)(int k, float cmd_v);  /* cmd_v: previous tick's command */

static float ref_step(int k) { return k < 10 ? 0.0f : 150.0f; }
static float ref_ramp(int k) { return k * 0.5f < 222.0f ? k * 0.5f : 222.0f; }
static float ref_max(int k) { (void)k; return 222.0f; }
static float ref_stop_restart(int k) { return k < 200 ? 150.0f : (k < 300 ? 0.0f : 100.0f); }
static float ref_low(int k) { (void)k; return 50.0f; }
static float ref_mid(int k) { (void)k; return 120.0f; }

static float meas_plant(int k, float cmd_v) { (void)k; return plant_measure(cmd_v); }
static float meas_stall_then_free(int k, float cmd_v) { (void)cmd_v; return k < 250 ? 0.0f : 200.0f; }
static float meas_overspeed(int k, float cmd_v) { return k < 100 ? 200.0f : plant_measure(cmd_v); }

static void run_equivalence(const char *name, int n_steps, ref_fn_t ref_fn, meas_fn_t meas_fn, float noise_rpm)
{
    pid_controller_t pid;
    pid_init(&pid);
    reference_reset();
    plant_reset(noise_rpm);

    float prev_ref_rpm = 0.0f;
    float cmd_v = 0.0f;
    double max_diff_v = 0.0;
    for (int k = 0; k < n_steps; k++) {
        const float ref_rpm = ref_fn(k);
        if (ref_rpm != prev_ref_rpm) {  /* a console command was accepted */
            reference_set_ref(ref_rpm);
            if (ref_rpm == 0.0f) {
                pid_reset_integral(&pid);
            }
            prev_ref_rpm = ref_rpm;
        }
        const float meas_rpm = meas_fn(k, cmd_v);

        reference_actualizarControl(meas_rpm, DT_S);
        cmd_v = pid_update(&pid, units_rpm_to_rad_s(ref_rpm), units_rpm_to_rad_s(meas_rpm));

        CHECK_NEAR(pid.cmd_v, mandoV, EQUIV_TOL_V);
        CHECK_NEAR(pid.cmd_free_v, mandoLibre, EQUIV_TOL_V);
        CHECK_NEAR(pid.error_rad_s, errorRad, 1e-5);
        double d = fabs((double)pid.cmd_v - (double)mandoV);
        if (d > max_diff_v) {
            max_diff_v = d;
        }
    }
    printf("  equivalence %-22s %4d steps, max |cmd - cmd_ref| = %.2e V\n", name, n_steps, max_diff_v);
}

static void test_equivalence(void)
{
    run_equivalence("step 0->150", 500, ref_step, meas_plant, 0.0f);
    run_equivalence("ramp 0->222", 600, ref_ramp, meas_plant, 0.0f);
    run_equivalence("saturation (stall)", 400, ref_max, meas_stall_then_free, 0.0f);
    run_equivalence("150 -> 0 -> 100", 500, ref_stop_restart, meas_plant, 0.0f);
    run_equivalence("negative error", 400, ref_low, meas_overspeed, 0.0f);
    run_equivalence("noisy measurement", 500, ref_mid, meas_plant, 3.0f);
}

static void test_anti_windup(void)
{
    pid_controller_t pid;
    pid_init(&pid);
    const float ref_rad_s = units_rpm_to_rad_s(222.0f);

    /* 10 s saturated with the shaft stalled. */
    float integral_at_8s_v = 0.0f;
    for (int k = 0; k < 500; k++) {
        pid_update(&pid, ref_rad_s, 0.0f);
        if (k == 400) {
            integral_at_8s_v = pid.integral_v;
        }
    }
    CHECK_NEAR(pid.cmd_v, PID_CMD_LIMIT_V, 1e-6);
    CHECK(pid.cmd_free_v <= PID_CMD_LIMIT_V + 1e-5f);
    CHECK_NEAR(pid.integral_v, integral_at_8s_v, 1e-6);  /* integral does not grow */
    /* A plain integrator would hold KI*e*t = 1.372*23.25*10 = ~319 V here. */
    CHECK(pid.integral_v <= PID_CMD_LIMIT_V);

    /* Error drops to zero: the command must leave saturation on the next tick. */
    pid_update(&pid, ref_rad_s, ref_rad_s);
    CHECK(pid.cmd_v < PID_CMD_LIMIT_V);
    CHECK(pid.cmd_v <= PID_CMD_LIMIT_V - PID_KP_V_PER_RAD_S * ref_rad_s + 1e-4f);
}

static void test_stop(void)
{
    pid_controller_t pid;
    pid_init(&pid);
    for (int k = 0; k < 50; k++) {
        pid_update(&pid, 10.0f, 5.0f);
    }
    CHECK(pid.integral_v > 0.0f);

    pid_reset_integral(&pid);  /* immediate stop from the console */
    CHECK(pid.integral_v == 0.0f);

    /* ref == 0: outputs zero, but the derivative keeps tracking (MAPPING I3). */
    pid_update(&pid, 0.0f, 8.0f);
    CHECK(pid.cmd_v == 0.0f && pid.cmd_free_v == 0.0f && pid.integral_v == 0.0f);
    CHECK(pid.deriv_rad_s2 > 0.0f);
    CHECK(pid.speed_prev_rad_s == 8.0f);
}

int main(void)
{
    test_equivalence();
    test_anti_windup();
    test_stop();
    return TEST_SUMMARY("test_pid");
}
