/*
 * Emscripten replacement for NSI main.c
 *
 * With PROXY_TO_PTHREAD, the C main() runs on a worker thread.
 * We boot the Zephyr kernel here, start the HW event loop, and
 * the kernel's bg_thread_main will call app_main() (renamed from
 * main() via the override header) for the application entry point.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/threading.h>
#endif

#include "nsi_cpu_ctrl.h"
#include "nsi_tasks.h"
#include "nsi_hw_scheduler.h"
#include "nsi_cpun_if.h"

static int max_exit_code;

void nsi_exit_inner(int exit_code)
{
    if (exit_code > max_exit_code) {
        max_exit_code = exit_code;
    }
    nsi_run_tasks(NSITASK_ON_EXIT_PRE_LEVEL);
    nsif_cpun_cleanup(0);
    nsi_run_tasks(NSITASK_ON_EXIT_POST_LEVEL);
    nsi_hws_cleanup();
}

void nsi_exit(int exit_code)
{
    nsi_exit_inner(exit_code);
#ifdef __EMSCRIPTEN__
    emscripten_force_exit(exit_code);
#endif
}

/*
 * #undef main so we define the REAL C entry point here.
 * The override header #defines main -> app_main, which renames
 * the Zephyr app's main and the kernel's call to it.
 */
#undef main

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    printf("[nsi] Booting Zephyr kernel...\n");

    nsi_run_tasks(NSITASK_PRE_BOOT_1_LEVEL);
    nsi_hws_init();
    nsi_run_tasks(NSITASK_PRE_BOOT_2_LEVEL);
    nsi_run_tasks(NSITASK_HW_INIT_LEVEL);

    nsif_cpun_pre_hw_init_hooks(0);

    printf("[nsi] Starting CPU...\n");
    nsi_cpu_auto_boot();

    nsi_run_tasks(NSITASK_PRE_BOOT_3_LEVEL);
    nsi_run_tasks(NSITASK_FIRST_SLEEP_LEVEL);

    printf("[nsi] Entering HW event loop...\n");

    /*
     * With PROXY_TO_PTHREAD, we're on a worker thread, so blocking is fine.
     * The HW event loop advances simulation time and wakes kernel threads
     * when their timers expire.
     */
    while (true) {
        nsi_hws_one_event();
    }

    return 0;
}
