/* Tachometer-loss detector (SPEC §6). */
#include "app_config.h"
#include "tacho_model.h"
#include "test_util.h"

int main(void)
{
    const float cmd_high_v = TACHO_LOSS_CMD_FRACTION * PID_CMD_LIMIT_V;  /* exactly at threshold */
    const float speed_low_rpm = 0.0f;
    const int window_ticks = (int)(TACHO_LOSS_TIME_S / CONTROL_PERIOD_S + 0.5f);  /* 100 */
    tacho_loss_t loss = {0};

    /* Condition held exactly 2 s: no fault yet; one tick more: fault. */
    int fired = 0;
    for (int k = 0; k < window_ticks; k++) {
        fired += tacho_loss_update(&loss, cmd_high_v, speed_low_rpm);
    }
    CHECK(fired == 0);
    CHECK(tacho_loss_update(&loss, cmd_high_v, speed_low_rpm));
    CHECK(loss.ticks == 0u);  /* restarts after reporting */

    /* Any healthy tick restarts the window. */
    loss = (tacho_loss_t){0};
    for (int k = 0; k < window_ticks; k++) {
        (void)tacho_loss_update(&loss, cmd_high_v, speed_low_rpm);
    }
    CHECK(!tacho_loss_update(&loss, cmd_high_v, TACHO_LOSS_SPEED_FRACTION * REF_MAX_RPM));  /* speed at threshold: healthy */
    CHECK(loss.ticks == 0u);

    /* Command just below threshold never fires (normal low-speed operation). */
    loss = (tacho_loss_t){0};
    fired = 0;
    for (int k = 0; k < 10 * window_ticks; k++) {
        fired += tacho_loss_update(&loss, cmd_high_v - 0.01f, speed_low_rpm);
    }
    CHECK(fired == 0);

    return TEST_SUMMARY("test_tacho_loss");
}
