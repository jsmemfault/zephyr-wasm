/*
 * Emscripten replacement for timer_model.c
 * Uses emscripten_get_now() instead of clock_gettime().
 */
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "nsi_hw_scheduler.h"
#include "irq_ctrl.h"
#include "nsi_timer_model.h"

/* Timer tick IRQ - must match Zephyr's definition */
#ifndef TIMER_TICK_IRQ
#define TIMER_TICK_IRQ 0
#endif

#ifndef PHONY_HARD_IRQ
#define PHONY_HARD_IRQ 0
#endif

static uint64_t tick_period;
static uint64_t next_tick_time;
static uint64_t wake_time = UINT64_MAX;
static bool timer_enabled;
static int64_t silent_ticks;
static int64_t rtc_offset;
static double rt_ratio = 1.0;
static uint64_t boot_time_us;

/* HW event timer */
static uint64_t hw_timer_timer = UINT64_MAX;

void hwtimer_timer_reached(void)
{
    if (!timer_enabled) {
        hw_timer_timer = UINT64_MAX;
        return;
    }

    uint64_t now = nsi_hws_get_time();

    if (now >= next_tick_time) {
        if (silent_ticks > 0) {
            silent_ticks--;
        } else {
            hw_irq_ctrl_set_irq(TIMER_TICK_IRQ);
        }
        next_tick_time += tick_period;
    }

    /* Schedule next event */
    hw_timer_timer = next_tick_time;
    if (wake_time < hw_timer_timer) {
        hw_timer_timer = wake_time;
    }
}

static uint64_t get_host_us(void)
{
#ifdef __EMSCRIPTEN__
    return (uint64_t)(emscripten_get_now() * 1000.0);
#else
    return 0;
#endif
}

void hwtimer_set_real_time_mode(bool enable)
{
    /* Real-time mode is a no-op in WASM - we're driven by the browser event loop */
    (void)enable;
}

void hwtimer_enable(uint64_t period)
{
    tick_period = period;
    timer_enabled = true;
    next_tick_time = nsi_hws_get_time() + period;
    hw_timer_timer = next_tick_time;
}

void hwtimer_wake_in_time(uint64_t time)
{
    wake_time = time;
    if (wake_time < hw_timer_timer) {
        hw_timer_timer = wake_time;
    }
}

void hwtimer_set_silent_ticks(int64_t n)
{
    silent_ticks = n;
}

int64_t hwtimer_get_pending_silent_ticks(void)
{
    return silent_ticks;
}

void hwtimer_reset_rtc(void)
{
    rtc_offset = 0;
    boot_time_us = get_host_us();
}

void hwtimer_set_rtc_offset(int64_t offset)
{
    rtc_offset = offset;
}

void hwtimer_set_rt_ratio(double ratio)
{
    rt_ratio = ratio;
}

void hwtimer_adjust_rtc_offset(int64_t delta)
{
    rtc_offset += delta;
}

void hwtimer_adjust_rt_ratio(double ratio)
{
    rt_ratio *= ratio;
}

int64_t hwtimer_get_simu_rtc_time(void)
{
    return nsi_hws_get_time() + rtc_offset;
}

void hwtimer_get_pseudohost_rtc_time(uint32_t *nsec, uint64_t *sec)
{
    uint64_t us = get_host_us();
    *sec = us / 1000000ULL;
    *nsec = (uint32_t)((us % 1000000ULL) * 1000ULL);
}

uint64_t get_host_us_time(void)
{
    return get_host_us();
}

/* Register HW event - called from constructor or init */
static void hwtimer_init(void)
{
    hwtimer_reset_rtc();
    hw_timer_timer = UINT64_MAX;

    /* Register with emscripten HW scheduler */
    extern void emscripten_register_hw_event(uint64_t *timer,
                                             void (*callback)(void), int prio);
    emscripten_register_hw_event(&hw_timer_timer, hwtimer_timer_reached, 0);
}

/* Use constructor to register during startup */
__attribute__((constructor))
static void hwtimer_init_constructor(void)
{
    hwtimer_init();
}
