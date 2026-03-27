/*
 * Linker section sentinels and iterable section arrays for emscripten.
 *
 * With emscripten_sections_override.h, TYPE_SECTION_START/END are
 * declared as pointers (not arrays). This file defines those pointers
 * and the backing storage, and populates them via constructors.
 */
#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/display/cfb.h>
#include <zephyr/logging/log_backend.h>

/* ============================================================
 * Init entry arrays
 *
 * The kernel iterates init entries per level via:
 *   for (entry = levels[level]; entry < levels[level+1]; entry++)
 * where levels[] = { __init_EARLY_start, __init_PRE_KERNEL_1_start, ... }
 *
 * We use proper types and populate POST_KERNEL with the display device.
 * ============================================================ */

/* Display device extern - defined in display_sdl.c (non-static via our override) */
extern const struct device __device_dts_ord_12;

/*
 * Init sections: all empty. Device init happens manually in nsi_main.
 * These are declared as extern arrays in init.c, so we define matching arrays.
 * All zero-length arrays at file scope have the same address per symbol,
 * which means levels[N] == levels[N+1] → 0 iterations per level.
 */
const struct init_entry __init_EARLY_start[0] = {};
const struct init_entry __init_PRE_KERNEL_1_start[0] = {};
const struct init_entry __init_PRE_KERNEL_2_start[0] = {};
const struct init_entry __init_POST_KERNEL_start[0] = {};
const struct init_entry __init_APPLICATION_start[0] = {};
const struct init_entry __init_end[0] = {};
/* __init_start is also referenced */
const struct init_entry __init_start[0] = {};

/* ============================================================
 * Device list sentinels
 * ============================================================ */
const char __device_start[0] = {};
const char __device_end[0] = {};

/* ============================================================
 * NSI task sentinels
 * ============================================================ */
const char __nsi_PRE_BOOT_1_tasks_start[0] = {};
const char __nsi_PRE_BOOT_1_tasks_end[0] = {};
const char __nsi_PRE_BOOT_2_tasks_start[0] = {};
const char __nsi_PRE_BOOT_2_tasks_end[0] = {};
const char __nsi_HW_INIT_tasks_start[0] = {};
const char __nsi_HW_INIT_tasks_end[0] = {};
const char __nsi_PRE_BOOT_3_tasks_start[0] = {};
const char __nsi_PRE_BOOT_3_tasks_end[0] = {};
const char __nsi_FIRST_SLEEP_tasks_start[0] = {};
const char __nsi_FIRST_SLEEP_tasks_end[0] = {};
const char __nsi_ON_EXIT_PRE_tasks_start[0] = {};
const char __nsi_ON_EXIT_PRE_tasks_end[0] = {};
const char __nsi_ON_EXIT_POST_tasks_start[0] = {};
const char __nsi_ON_EXIT_POST_tasks_end[0] = {};

/* ============================================================
 * NSI HW events / tasks end sentinel
 * ============================================================ */
const char __nsi_hw_events_start[0] = {};
const char __nsi_hw_events_end[0] = {};
const char __nsi_tasks_end[0] = {};

/* ============================================================
 * CFB font list
 * ============================================================ */
extern struct cfb_font font1016;
extern struct cfb_font font1524;
extern struct cfb_font font2032;

#define NUM_CFB_FONTS 3
static struct cfb_font cfb_font_storage[NUM_CFB_FONTS];

struct cfb_font *_cfb_font_list_start = 0;
struct cfb_font *_cfb_font_list_end = 0;

/* ============================================================
 * Log backend list
 * ============================================================ */
extern struct log_backend log_backend_emscripten;

#define NUM_LOG_BACKENDS 1
static struct log_backend log_backend_storage[NUM_LOG_BACKENDS];

struct log_backend *_log_backend_list_start = 0;
struct log_backend *_log_backend_list_end = 0;

/* ============================================================
 * Log const/dynamic lists (empty - no log sources registered)
 * ============================================================ */
/* Types must match what the logging headers declare */
#include <zephyr/logging/log_core.h>
struct log_source_const_data *_log_const_list_start = 0;
struct log_source_const_data *_log_const_list_end = 0;
struct log_source_dynamic_data *_log_dynamic_list_start = 0;
struct log_source_dynamic_data *_log_dynamic_list_end = 0;
void *_log_link_list_start = 0;
void *_log_link_list_end = 0;

/* ============================================================
 * Shell lists
 * ============================================================ */
#include <zephyr/shell/shell.h>

/* Shell instances (empty — shell is initialized manually, not via iteration) */
void *_shell_list_start = 0;
void *_shell_list_end = 0;

/* Shell root commands — registered via SHELL_CMD_REGISTER (now non-static) */
extern const union shell_cmd_entry shell_cmd_cfb;
extern const union shell_cmd_entry shell_cmd_clear;
extern const union shell_cmd_entry shell_cmd_device;
extern const union shell_cmd_entry shell_cmd_devmem;
extern const union shell_cmd_entry shell_cmd_help;
extern const union shell_cmd_entry shell_cmd_history;
extern const union shell_cmd_entry shell_cmd_kernel;
extern const union shell_cmd_entry shell_cmd_mflt;
extern const union shell_cmd_entry shell_cmd_rem;
extern const union shell_cmd_entry shell_cmd_resize;
extern const union shell_cmd_entry shell_cmd_retval;
extern const union shell_cmd_entry shell_cmd_shell;

#define NUM_SHELL_ROOT_CMDS 12
static union shell_cmd_entry shell_root_cmds_storage[NUM_SHELL_ROOT_CMDS];
union shell_cmd_entry *_shell_root_cmds_list_start = 0;
union shell_cmd_entry *_shell_root_cmds_list_end = 0;

/* Subcmds and dynamic subcmds (empty — static subcmds are inline) */
void *_shell_subcmds_list_start = 0;
void *_shell_subcmds_list_end = 0;
void *_shell_dynamic_subcmds_list_start = 0;
void *_shell_dynamic_subcmds_list_end = 0;

/* ============================================================
 * Device list (iterable section version)
 * The device list is an array of struct device (not pointers).
 * ============================================================ */
struct device *_device_list_start = 0;
struct device *_device_list_end = 0;

/* ============================================================
 * Static thread data list (empty)
 * ============================================================ */
void *__static_thread_data_list_start = 0;
void *__static_thread_data_list_end = 0;

/* ============================================================
 * Additional init sentinels and arrays
 * ============================================================ */
void *__zephyr_init_array_start = 0;
void *__zephyr_init_array_end = 0;

/* ============================================================
 * Kernel heap / mem slab lists (empty - heap initialized manually)
 * ============================================================ */
void *_k_heap_list_start = 0;
void *_k_heap_list_end = 0;
void *_k_mem_slab_list_start = 0;
void *_k_mem_slab_list_end = 0;

/* System heap - must be initialized manually since SYS_INIT is bypassed */
extern struct k_heap _system_heap;

/* ============================================================
 * Native tasks (legacy native_sim task system, separate from NSI)
 * ============================================================ */
void *__native_PRE_BOOT_1_tasks_start = 0;
void *__native_PRE_BOOT_2_tasks_start = 0;
void *__native_PRE_BOOT_3_tasks_start = 0;
void *__native_FIRST_SLEEP_tasks_start = 0;
void *__native_ON_EXIT_tasks_start = 0;
void *__native_tasks_end = 0;

/* ============================================================
 * Stubs for missing POSIX functions in emscripten
 * ============================================================ */
#include <pthread.h>
int pthread_setname_np(pthread_t thread, const char *name)
{
    (void)thread;
    (void)name;
    return 0;
}

void __stdout_hook_install(int (*hook)(int c))
{
    (void)hook;
}

/*
 * In WASM, all Zephyr threads are real pthreads running concurrently.
 * The original nsif_cpu0_irq_raised_from_sw in irq_handler.c checks
 * posix_is_cpu_running() and crashes if called from a "HW thread".
 * In WASM this check is invalid since all threads run concurrently.
 * The original is renamed to _original via the override header.
 */
extern void posix_irq_handler(void);
extern int hw_irq_ctrl_get_highest_prio_irq(void);

#undef nsif_cpu0_irq_raised_from_sw
void nsif_cpu0_irq_raised_from_sw(void)
{
    if (hw_irq_ctrl_get_highest_prio_irq() != -1) {
        posix_irq_handler();
    }
}

/* ============================================================
 * Populate iterable section arrays at startup
 * ============================================================ */
__attribute__((constructor(200)))
static void _init_iterable_sections(void)
{
    /* CFB fonts */
    cfb_font_storage[0] = font1016;
    cfb_font_storage[1] = font1524;
    cfb_font_storage[2] = font2032;
    _cfb_font_list_start = &cfb_font_storage[0];
    _cfb_font_list_end = &cfb_font_storage[NUM_CFB_FONTS];

    /* Log backends */
    log_backend_storage[0] = *(struct log_backend *)&log_backend_emscripten;
    _log_backend_list_start = &log_backend_storage[0];
    _log_backend_list_end = &log_backend_storage[NUM_LOG_BACKENDS];

    /* Device list - point at the display device directly.
     * The device list iteration expects contiguous struct device objects.
     * Since we only have one device, point at it directly. */
    _device_list_start = (struct device *)&__device_dts_ord_12;
    _device_list_end = (struct device *)(&__device_dts_ord_12 + 1);

    /* Initialize the system heap - bypassed SYS_INIT(statics_init, PRE_KERNEL_1) */
    k_heap_init(&_system_heap, _system_heap.heap.init_mem,
                _system_heap.heap.init_bytes);

    /* Shell root commands — sorted alphabetically (shell expects sorted) */
    shell_root_cmds_storage[0] = shell_cmd_cfb;
    shell_root_cmds_storage[1] = shell_cmd_clear;
    shell_root_cmds_storage[2] = shell_cmd_device;
    shell_root_cmds_storage[3] = shell_cmd_devmem;
    shell_root_cmds_storage[4] = shell_cmd_help;
    shell_root_cmds_storage[5] = shell_cmd_history;
    shell_root_cmds_storage[6] = shell_cmd_kernel;
    shell_root_cmds_storage[11] = shell_cmd_mflt;
    shell_root_cmds_storage[7] = shell_cmd_rem;
    shell_root_cmds_storage[8] = shell_cmd_resize;
    shell_root_cmds_storage[9] = shell_cmd_retval;
    shell_root_cmds_storage[10] = shell_cmd_shell;
    _shell_root_cmds_list_start = &shell_root_cmds_storage[0];
    _shell_root_cmds_list_end = &shell_root_cmds_storage[NUM_SHELL_ROOT_CMDS];
}
