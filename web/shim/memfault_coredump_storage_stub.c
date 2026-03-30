/*
 * Stubs for WASM: coredump storage, platform boot, debug halt.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "memfault/panics/platform/coredump.h"
#include "memfault/core/platform/core.h"
#include "memfault/core/platform/device_info.h"

/*
 * Override the weak memfault_platform_get_device_info from the Zephyr port.
 * This provides our WASM-specific device identity.
 */
void memfault_platform_get_device_info(sMemfaultDeviceInfo *info)
{
    *info = (sMemfaultDeviceInfo){
        .device_serial = "WASM-001",
        .software_type = "wefault-zephyr-wasm",
        .software_version = "0.1.0",
        .hardware_version = "wasm-sim-v1",
    };
}

void memfault_platform_coredump_storage_get_info(sMfltCoredumpStorageInfo *info)
{
    *info = (sMfltCoredumpStorageInfo){
        .size = 0,
    };
}

bool memfault_platform_coredump_storage_read(uint32_t offset, void *data,
                                              size_t read_len)
{
    return false;
}

bool memfault_platform_coredump_storage_erase(uint32_t offset, size_t erase_len)
{
    return true;
}

bool memfault_platform_coredump_storage_write(uint32_t offset,
                                               const void *data,
                                               size_t data_len)
{
    return false;
}

void memfault_platform_coredump_storage_clear(void)
{
}

bool memfault_coredump_has_valid_coredump(size_t *total_size_out)
{
    if (total_size_out) {
        *total_size_out = 0;
    }
    return false;
}

/* Debug halt — no debugger in WASM */
void memfault_platform_halt_if_debugging(void)
{
    /* No-op */
}

/*
 * Derive a build ID from compile-time constants.
 * This gives each build a unique ID so Memfault can match symbol files.
 * The SDK's g_memfault_sdk_derived_build_id is patched at startup.
 */
#include "memfault/core/build_info.h"

extern uint8_t g_memfault_sdk_derived_build_id[];

__attribute__((constructor(250)))
static void _set_build_id(void)
{
    /* Simple hash of build timestamp string */
    const char *ts = __DATE__ " " __TIME__;
    uint8_t hash[20] = {0};
    for (int i = 0; ts[i]; i++) {
        hash[i % 20] ^= (uint8_t)ts[i];
        hash[(i + 7) % 20] += (uint8_t)ts[i];
    }
    /* Mark as a valid "MemfaultBuildIdType_MemfaultBuildIdSha1" */
    for (int i = 0; i < 20; i++) {
        g_memfault_sdk_derived_build_id[i] = hash[i];
    }
}

/* Platform boot — we own all the buffers since we don't compile
 * memfault_platform_core.c (its static buffers would conflict). */
#include "memfault/core/reboot_tracking.h"
#include "memfault/core/event_storage.h"
#include "memfault/core/trace_event.h"
#include "memfault/core/build_info.h"
#include "memfault/metrics/metrics.h"
#include "memfault/ports/reboot_reason.h"

static uint8_t s_reboot_tracking[MEMFAULT_REBOOT_TRACKING_REGION_SIZE];
static uint8_t s_event_storage[CONFIG_MEMFAULT_EVENT_STORAGE_SIZE];

int memfault_platform_boot(void)
{
    sResetBootupInfo reset_info = { 0 };
    memfault_reboot_tracking_boot(s_reboot_tracking, &reset_info);

    const sMemfaultEventStorageImpl *evt =
        memfault_events_storage_boot(s_event_storage, sizeof(s_event_storage));
    memfault_trace_event_boot(evt);

    sMemfaultMetricBootInfo boot_info = {
        .unexpected_reboot_count = memfault_reboot_tracking_get_crash_count(),
    };
    memfault_metrics_boot(evt, &boot_info);
    memfault_build_info_dump();
    return 0;
}

/* Functions that memfault_platform_core.c normally provides */
void memfault_reboot_reason_get(sResetBootupInfo *info) {
    *info = (sResetBootupInfo) { .reset_reason = kMfltRebootReason_PowerOnReset };
}

uint64_t memfault_platform_get_time_since_boot_ms(void) {
    extern int64_t k_uptime_get(void);
    return (uint64_t)k_uptime_get();
}
