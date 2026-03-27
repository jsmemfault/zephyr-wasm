/*
 * Constructor-based init dispatch for emscripten.
 * Replaces Zephyr's linker-section iteration with a runtime registry.
 */
#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <string.h>

#define MAX_INIT_ENTRIES 128
#define MAX_DEVICES 32

struct init_registry_entry {
    int level;
    int prio;
    int (*init_fn)(void);
};

static struct init_registry_entry init_registry[MAX_INIT_ENTRIES];
static int init_registry_count;

static const struct device *device_registry[MAX_DEVICES];
static int device_registry_count;

void __emscripten_register_init(int level, int prio,
                                int (*init_fn)(void))
{
    if (init_registry_count < MAX_INIT_ENTRIES) {
        init_registry[init_registry_count].level = level;
        init_registry[init_registry_count].prio = prio;
        init_registry[init_registry_count].init_fn = init_fn;
        init_registry_count++;
    }
}

void __emscripten_register_device(const struct device *dev)
{
    if (device_registry_count < MAX_DEVICES) {
        device_registry[device_registry_count++] = dev;
    }
}

/* Called during boot to dispatch registered init functions by level */
void emscripten_dispatch_init(int level)
{
    /* Simple priority sort within level */
    for (int prio = 0; prio < 100; prio++) {
        for (int i = 0; i < init_registry_count; i++) {
            if (init_registry[i].level == level &&
                init_registry[i].prio == prio &&
                init_registry[i].init_fn != NULL) {
                init_registry[i].init_fn();
                init_registry[i].init_fn = NULL; /* Mark as done */
            }
        }
    }
}

/* Manual heap initialization - called early in boot */
void emscripten_heap_init(void)
{
    /* The system heap needs manual init since K_HEAP_DEFINE uses linker sections */
    extern char _system_heap_buf[];
    extern struct k_heap _system_heap;
    k_heap_init(&_system_heap, _system_heap_buf, CONFIG_HEAP_MEM_POOL_SIZE);
}

/*
 * Manual device initialization for WASM.
 * Since linker-section-based init doesn't work, we call device_init()
 * explicitly on devices that need it.
 * This is called from a Zephyr thread context (via SYS_INIT equivalent).
 */
#include <zephyr/device.h>

extern const struct device __device_dts_ord_12; /* display device */

static int emscripten_device_init(void)
{
    /* Initialize the display device */
    int rc = device_init(&__device_dts_ord_12);
    if (rc && rc != -EALREADY) {
        printk("emscripten: display device init failed: %d\n", rc);
    }
    return 0;
}

/*
 * We need this to run at POST_KERNEL level, but SYS_INIT uses
 * linker sections which we've bypassed. Instead, we hook into
 * the kernel's init by overriding z_sys_init_run_level.
 */
