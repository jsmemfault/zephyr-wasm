/*
 * Emscripten replacement for nsi_hw_scheduler.c
 * Removes POSIX signal handling, keeps event dispatch.
 */
#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include <stdio.h>
#include "nsi_hw_scheduler.h"
#include "nsi_tasks.h"

/* Global simulation time in microseconds */
uint64_t nsi_simu_time;

/* HW event registration - constructor-based for emscripten */
#define MAX_HW_EVENTS 32

struct emscripten_hw_event {
    uint64_t *timer;
    void (*callback)(void);
    int prio;
};

static struct emscripten_hw_event hw_events[MAX_HW_EVENTS];
static int n_hw_events;
static uint64_t end_of_time = UINT64_MAX;
static bool stop_requested;

void emscripten_register_hw_event(uint64_t *timer, void (*callback)(void), int prio)
{
    if (n_hw_events < MAX_HW_EVENTS) {
        hw_events[n_hw_events].timer = timer;
        hw_events[n_hw_events].callback = callback;
        hw_events[n_hw_events].prio = prio;
        n_hw_events++;
    }
}

void nsi_hws_init(void)
{
    /* No signal handlers in WASM */
    nsi_simu_time = 0;
    stop_requested = false;

    /* HW events registered via NSI_HW_EVENT macro override (constructors) */
}

void nsi_hws_cleanup(void)
{
    /* Nothing to clean up */
}

void nsi_hws_set_end_of_time(uint64_t t)
{
    end_of_time = t;
}

void nsi_hws_find_next_event(void)
{
    /* Events self-schedule by updating their timer pointers */
}

uint64_t nsi_hws_get_next_event_time(void)
{
    uint64_t next = end_of_time;
    for (int i = 0; i < n_hw_events; i++) {
        if (*hw_events[i].timer < next) {
            next = *hw_events[i].timer;
        }
    }
    return next;
}

void nsi_hws_one_event(void)
{
    if (stop_requested) {
        return;
    }

    uint64_t next_time = nsi_hws_get_next_event_time();

    if (next_time >= end_of_time) {
        stop_requested = true;
        return;
    }

    nsi_simu_time = next_time;

    /* Fire all events at this time, sorted by priority.
     * Simple approach: scan all priorities that are actually registered. */
    bool fired;
    do {
        fired = false;
        int lowest_prio = INT32_MAX;
        int lowest_idx = -1;
        for (int i = 0; i < n_hw_events; i++) {
            if (*hw_events[i].timer == nsi_simu_time &&
                hw_events[i].prio < lowest_prio) {
                lowest_prio = hw_events[i].prio;
                lowest_idx = i;
            }
        }
        if (lowest_idx >= 0) {
            hw_events[lowest_idx].callback();
            fired = true;
        }
    } while (fired);
}
