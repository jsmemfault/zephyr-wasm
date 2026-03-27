/*
 * Force-included header that redirects Zephyr's linker-section-based
 * registration to __attribute__((constructor)) runtime registration.
 *
 * WASM/wasm-ld does not support custom linker sections, so we:
 * 1. Make all linker boundary symbols point to the same sentinel (zero iterations)
 * 2. Override SYS_INIT / DEVICE_DT_DEFINE to use constructor-based registration
 */

#ifndef EMSCRIPTEN_INIT_OVERRIDE_H
#define EMSCRIPTEN_INIT_OVERRIDE_H

#ifdef __EMSCRIPTEN__

/*
 * Sentinel symbols: start == end means Zephyr's iteration loops execute 0 times.
 * We then manually dispatch init functions from our constructor registry.
 */

/* Init entry sentinels */
#include <zephyr/init.h>

/* Device sentinels */
#include <zephyr/device.h>

/* NSI HW event sentinels */
struct nsi_hw_event;
extern struct nsi_hw_event __nsi_hw_events_sentinel[];

/* Registration API for constructor-based init */
void __emscripten_register_init(int level, int prio,
                                int (*init_fn)(void));
void __emscripten_register_device(const struct device *dev);

#endif /* __EMSCRIPTEN__ */
#endif /* EMSCRIPTEN_INIT_OVERRIDE_H */
