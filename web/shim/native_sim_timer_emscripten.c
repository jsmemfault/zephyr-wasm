/*
 * Replacement for native_sim_timer.c for Emscripten/WASM.
 * Identical to the original but with the init function made non-static
 * and callable as emscripten_timer_init() since SYS_INIT is bypassed.
 */
#include <zephyr/types.h>
#include <zephyr/irq.h>
#include <zephyr/init.h>
#include <zephyr/drivers/timer/system_timer.h>
#include <zephyr/sys_clock.h>
#include "nsi_hw_scheduler.h"
#include "nsi_timer_model.h"
#include "soc.h"

static uint64_t tick_period; /* System tick period in microseconds */
static uint64_t last_tick_time;

uint32_t sys_clock_cycle_get_32(void)
{
	return nsi_hws_get_time();
}

uint64_t sys_clock_cycle_get_64(void)
{
	return nsi_hws_get_time();
}

static void np_timer_isr(const void *arg)
{
	ARG_UNUSED(arg);
	uint64_t now = nsi_hws_get_time();
	int32_t elapsed_ticks = (now - last_tick_time) / tick_period;
	last_tick_time += elapsed_ticks * tick_period;
	sys_clock_announce(elapsed_ticks);
}

void np_timer_isr_test_hook(const void *arg)
{
	np_timer_isr(NULL);
}

void sys_clock_set_timeout(int32_t ticks, bool idle)
{
	ARG_UNUSED(idle);
#if defined(CONFIG_TICKLESS_KERNEL)
	uint64_t silent_ticks;
	if (ticks == K_TICKS_FOREVER) {
		silent_ticks = INT64_MAX;
	} else if (ticks > 0) {
		silent_ticks = ticks - 1;
	} else {
		silent_ticks = 0;
	}
	hwtimer_set_silent_ticks(silent_ticks);
#endif
}

uint32_t sys_clock_elapsed(void)
{
	if (tick_period == 0) {
		return 0;  /* Not yet initialized */
	}
	return (nsi_hws_get_time() - last_tick_time) / tick_period;
}

void sys_clock_disable(void)
{
	irq_disable(TIMER_TICK_IRQ);
	hwtimer_set_silent_ticks(INT64_MAX);
}

/* Non-static so it can be called from app code */
void emscripten_timer_init(void)
{
	static bool initialized = false;
	if (initialized) {
		return;
	}
	initialized = true;

	tick_period = 1000000UL / CONFIG_SYS_CLOCK_TICKS_PER_SEC;
	last_tick_time = nsi_hws_get_time();
	hwtimer_enable(tick_period);

	IRQ_CONNECT(TIMER_TICK_IRQ, 1, np_timer_isr, 0, 0);
	irq_enable(TIMER_TICK_IRQ);
}
