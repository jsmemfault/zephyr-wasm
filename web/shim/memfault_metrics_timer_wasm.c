/*
 * Memfault metrics timer for WASM.
 * Uses Zephyr k_timer to trigger heartbeat collection.
 */
#include <zephyr/kernel.h>
#include "memfault/metrics/platform/timer.h"

static MemfaultPlatformTimerCallback *s_callback;
static struct k_timer s_metrics_timer;

static void metrics_timer_expiry(struct k_timer *timer)
{
    if (s_callback) {
        s_callback();
    }
}

bool memfault_platform_metrics_timer_boot(
    uint32_t period_sec, MemfaultPlatformTimerCallback *callback)
{
    s_callback = callback;
    k_timer_init(&s_metrics_timer, metrics_timer_expiry, NULL);
    k_timer_start(&s_metrics_timer, K_SECONDS(period_sec),
                  K_SECONDS(period_sec));
    return true;
}
