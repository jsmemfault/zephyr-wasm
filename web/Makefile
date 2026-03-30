# web/Makefile - Emscripten build of Zephyr native_sim for WASM
#
# Prerequisites:
#   1. Run ./scripts/docker_build.sh to generate build_sim_artifacts/
#   2. emcc must be on PATH (brew install emscripten)
#
# Usage:
#   cd web && make -j$(nproc)

ZEPHYR_BASE ?= $(HOME)/zephyrproject/zephyr
MEMFAULT_SDK ?= $(HOME)/zephyrproject/modules/lib/memfault-firmware-sdk
PROJECT_DIR := $(abspath ..)
ARTIFACTS   := $(PROJECT_DIR)/build_sim_artifacts
BUILD_DIR   := $(PROJECT_DIR)/build_wasm
SHIM_DIR    := $(abspath shim)

EMCC  := emcc
EMAR  := emar

# Output
TARGET := $(BUILD_DIR)/wefault.html

# ============================================================
# Include paths
# ============================================================
INCLUDES := \
	-I$(ARTIFACTS)/include/generated/zephyr \
	-I$(ARTIFACTS)/include/generated \
	-I$(ZEPHYR_BASE)/include \
	-I$(ZEPHYR_BASE)/kernel/include \
	-I$(ZEPHYR_BASE)/arch/posix/include \
	-I$(ZEPHYR_BASE)/soc/native/inf_clock \
	-I$(ZEPHYR_BASE)/boards/native/native_sim \
	-I$(ZEPHYR_BASE)/scripts/native_simulator/common/src/include \
	-I$(ZEPHYR_BASE)/scripts/native_simulator/common/src \
	-I$(ZEPHYR_BASE)/scripts/native_simulator/native/src/include \
	-I$(ZEPHYR_BASE)/scripts/native_simulator/native/src \
	-I$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/thread/.. \
	-I$(ZEPHYR_BASE)/drivers/display \
	-I$(MEMFAULT_SDK)/components/include \
	-I$(MEMFAULT_SDK)/ports/include \
	-I$(MEMFAULT_SDK)/ports/zephyr/config \
	-I$(MEMFAULT_SDK)/ports/zephyr/include \
	-I$(SHIM_DIR)

# ============================================================
# Compiler flags
# ============================================================
CFLAGS := \
	-DKERNEL \
	-D__ZEPHYR__=1 \
	-DK_HEAP_MEM_POOL_SIZE=65536 \
	-D__EMSCRIPTEN__=1 \
	-DCONFIG_ARCH_POSIX=1 \
	-DNSI_RUNNER_BUILD \
	-imacros $(ARTIFACTS)/include/generated/zephyr/autoconf.h \
	-imacros $(SHIM_DIR)/memfault_autoconf_extra.h \
	-imacros $(MEMFAULT_SDK)/ports/zephyr/include/memfault/ports/zephyr/include_compatibility.h \
	-include $(SHIM_DIR)/emscripten_sections_override.h \
	-pthread \
	-std=gnu11 \
	-Os \
	-g \
	-ffunction-sections \
	-fdata-sections \
	-Wno-unused-function \
	-Wno-implicit-function-declaration \
	-Wno-int-conversion \
	$(INCLUDES)

# ============================================================
# Emscripten link flags
# ============================================================
LDFLAGS := \
	-pthread \
	-sPROXY_TO_PTHREAD=1 \
	-sUSE_SDL=2 \
	-sALLOW_MEMORY_GROWTH=1 \
	-sINITIAL_MEMORY=134217728 \
	-sPTHREAD_POOL_SIZE=8 \
	-sEXIT_RUNTIME=1 \
	-sFORCE_FILESYSTEM=1 \
	-sASYNCIFY=0 \
	--shell-file $(abspath shell.html) \
	-sALLOW_TABLE_GROWTH \
	-sEXPORTED_FUNCTIONS='["_main","_keyboard_push_char"]' \
	-sEXPORTED_RUNTIME_METHODS='["ccall","cwrap"]' \
	-Os

# ============================================================
# Source files: Zephyr kernel & subsystems (from compile_commands.json)
# ============================================================
ZEPHYR_SRCS := \
	$(ZEPHYR_BASE)/lib/heap/heap.c \
	$(ZEPHYR_BASE)/lib/os/cbprintf_packaged.c \
	$(ZEPHYR_BASE)/lib/os/printk.c \
	$(ZEPHYR_BASE)/lib/os/sem.c \
	$(ZEPHYR_BASE)/lib/os/thread_entry.c \
	$(ZEPHYR_BASE)/lib/os/cbprintf_complete.c \
	$(ZEPHYR_BASE)/lib/os/cbprintf.c \
	$(ZEPHYR_BASE)/lib/os/assert.c \
	$(ZEPHYR_BASE)/lib/os/mpsc_pbuf.c \
	$(ZEPHYR_BASE)/lib/utils/dec.c \
	$(ZEPHYR_BASE)/lib/utils/hex.c \
	$(ZEPHYR_BASE)/lib/utils/rb.c \
	$(ZEPHYR_BASE)/lib/utils/timeutil.c \
	$(ZEPHYR_BASE)/lib/utils/bitarray.c \
	$(ZEPHYR_BASE)/lib/utils/ring_buffer.c \
	$(ZEPHYR_BASE)/subsys/fb/cfb.c \
	$(ZEPHYR_BASE)/subsys/fb/cfb_fonts.c \
	$(ZEPHYR_BASE)/subsys/fb/cfb_shell.c \
	$(ZEPHYR_BASE)/subsys/logging/log_core.c \
	$(ZEPHYR_BASE)/subsys/logging/log_mgmt.c \
	$(ZEPHYR_BASE)/subsys/logging/log_cache.c \
	$(ZEPHYR_BASE)/subsys/logging/log_msg.c \
	$(ZEPHYR_BASE)/subsys/logging/log_output.c \
	$(ZEPHYR_BASE)/subsys/tracing/tracing_none.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/kernel_shell.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/cycles.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/sleep.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/uptime.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/version.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/log-level.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/thread/thread.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/thread/list.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/thread/stacks.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/thread/suspend.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/thread/resume.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/kernel_service/thread/kill.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/device_service.c \
	$(ZEPHYR_BASE)/subsys/shell/modules/devmem_service.c \
	$(ZEPHYR_BASE)/subsys/shell/shell.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_fprintf.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_utils.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_ops.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_log_backend.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_help.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_cmds.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_history.c \
	$(ZEPHYR_BASE)/subsys/shell/shell_wildcard.c

# Kernel
ZEPHYR_SRCS += \
	$(ZEPHYR_BASE)/kernel/main_weak.c \
	$(ZEPHYR_BASE)/kernel/banner.c \
	$(ZEPHYR_BASE)/kernel/busy_wait.c \
	$(ZEPHYR_BASE)/kernel/device.c \
	$(ZEPHYR_BASE)/kernel/errno.c \
	$(ZEPHYR_BASE)/kernel/fatal.c \
	$(ZEPHYR_BASE)/kernel/init.c \
	$(ZEPHYR_BASE)/kernel/kheap.c \
	$(ZEPHYR_BASE)/kernel/mem_slab.c \
	$(ZEPHYR_BASE)/kernel/float.c \
	$(ZEPHYR_BASE)/kernel/version.c \
	$(ZEPHYR_BASE)/kernel/idle.c \
	$(ZEPHYR_BASE)/kernel/mailbox.c \
	$(ZEPHYR_BASE)/kernel/msg_q.c \
	$(ZEPHYR_BASE)/kernel/mutex.c \
	$(ZEPHYR_BASE)/kernel/queue.c \
	$(ZEPHYR_BASE)/kernel/sem.c \
	$(ZEPHYR_BASE)/kernel/stack.c \
	$(ZEPHYR_BASE)/kernel/system_work_q.c \
	$(ZEPHYR_BASE)/kernel/work.c \
	$(ZEPHYR_BASE)/kernel/condvar.c \
	$(ZEPHYR_BASE)/kernel/thread.c \
	$(ZEPHYR_BASE)/kernel/sched.c \
	$(ZEPHYR_BASE)/kernel/pipe.c \
	$(ZEPHYR_BASE)/kernel/timeslicing.c \
	$(ZEPHYR_BASE)/kernel/thread_monitor.c \
	$(ZEPHYR_BASE)/kernel/timeout.c \
	$(ZEPHYR_BASE)/kernel/timer.c \
	$(ZEPHYR_BASE)/kernel/poll.c \
	$(ZEPHYR_BASE)/kernel/mempool.c \
	$(ZEPHYR_BASE)/kernel/dynamic_disabled.c

# Arch/board/soc (keep non-platform-specific ones)
ZEPHYR_SRCS += \
	$(ZEPHYR_BASE)/arch/posix/core/cpuhalt.c \
	$(ZEPHYR_BASE)/arch/posix/core/fatal.c \
	$(ZEPHYR_BASE)/arch/posix/core/irq.c \
	$(ZEPHYR_BASE)/arch/posix/core/swap.c \
	$(ZEPHYR_BASE)/arch/posix/core/thread.c \
	$(ZEPHYR_BASE)/arch/posix/core/posix_core_nsi.c \
	$(ZEPHYR_BASE)/soc/native/inf_clock/soc.c \
	$(ZEPHYR_BASE)/soc/native/inf_clock/native_tasks.c \
	$(ZEPHYR_BASE)/soc/native/inf_clock/native_remap.c \
	$(ZEPHYR_BASE)/boards/native/native_sim/cmdline.c \
	$(ZEPHYR_BASE)/boards/native/native_sim/cpu_wait.c \
	$(ZEPHYR_BASE)/boards/native/native_sim/nsi_if.c \
	$(SHIM_DIR)/irq_handler_emscripten.c \
	$(ZEPHYR_BASE)/boards/native/native_sim/misc.c \
	$(ZEPHYR_BASE)/boards/native/native_sim/posix_arch_if.c

# Display driver (top-level, not the SDL bottom)
ZEPHYR_SRCS += \
	$(SHIM_DIR)/display_sdl_emscripten.c

# Timer & console drivers
ZEPHYR_SRCS += \
	$(ZEPHYR_BASE)/drivers/timer/sys_clock_init.c \
	$(SHIM_DIR)/native_sim_timer_emscripten.c

# Serial driver - excluded for WASM (no PTY support)
# ZEPHYR_SRCS += $(ZEPHYR_BASE)/drivers/serial/uart_native_pty.c

# SDL events (top-level, not the bottom)
ZEPHYR_SRCS += \
	$(ZEPHYR_BASE)/boards/native/common/sdl/sdl_events.c

# NSI common sources (non-shimmed)
ZEPHYR_SRCS += \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nce.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nct.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nsi_cpu_ctrl.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nsi_cpun_if.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nsi_errno.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nsi_host_trampolines.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nsi_tasks.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nsi_trace_varg.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/common/src/nsi_weak_stubs.c

# NSI native sources (non-shimmed)
ZEPHYR_SRCS += \
	$(ZEPHYR_BASE)/scripts/native_simulator/native/src/hw_counter.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/native/src/irq_ctrl.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/native/src/nsi_cmdline_common.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/native/src/nsi_cmdline.c \
	$(ZEPHYR_BASE)/scripts/native_simulator/native/src/nsi_trace.c

# ============================================================
# Application sources
# ============================================================
APP_SRCS := \
	$(PROJECT_DIR)/src/main.c \
	$(PROJECT_DIR)/src/cfb_font_jetbrains.c

# ============================================================
# Shim sources (replace POSIX/SDL/NSI files)
# ============================================================
SHIM_SRCS := \
	$(SHIM_DIR)/nsi_main_emscripten.c \
	$(SHIM_DIR)/nsi_hw_scheduler_emscripten.c \
	$(SHIM_DIR)/nsi_timer_model_emscripten.c \
	$(SHIM_DIR)/display_sdl_bottom_emscripten.c \
	$(SHIM_DIR)/sdl_events_bottom_emscripten.c \
	$(SHIM_DIR)/posix_arch_console_emscripten.c \
	$(SHIM_DIR)/log_backend_emscripten.c \
	$(SHIM_DIR)/nsi_sections_emscripten.c \
	$(SHIM_DIR)/emscripten_init_hooks.c \
	$(SHIM_DIR)/entropy_emscripten.c \
	$(SHIM_DIR)/keyboard_emscripten.c \
	$(SHIM_DIR)/shell_wasm.c \
	$(SHIM_DIR)/memfault_platform_http_wasm.c \
	$(SHIM_DIR)/memfault_coredump_storage_stub.c \
	$(SHIM_DIR)/memfault_metrics_timer_wasm.c \
	$(SHIM_DIR)/memfault_shell_wasm.c

# ============================================================
# Memfault SDK sources
# ============================================================
MEMFAULT_CORE_SRCS := \
	$(MEMFAULT_SDK)/components/core/src/memfault_batched_events.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_build_id.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_compact_log_serializer.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_core_utils.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_custom_data_recording.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_data_export.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_data_packetizer.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_data_source_rle.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_event_storage.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_heap_stats.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_log.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_log_data_source.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_ram_reboot_info_tracking.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_reboot_tracking_serializer.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_sdk_assert.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_serializer_helper.c \
	$(MEMFAULT_SDK)/components/core/src/memfault_trace_event.c

MEMFAULT_UTIL_SRCS := \
	$(MEMFAULT_SDK)/components/util/src/memfault_base64.c \
	$(MEMFAULT_SDK)/components/util/src/memfault_chunk_transport.c \
	$(MEMFAULT_SDK)/components/util/src/memfault_circular_buffer.c \
	$(MEMFAULT_SDK)/components/util/src/memfault_crc16_ccitt.c \
	$(MEMFAULT_SDK)/components/util/src/memfault_minimal_cbor.c \
	$(MEMFAULT_SDK)/components/util/src/memfault_rle.c \
	$(MEMFAULT_SDK)/components/util/src/memfault_varint.c

# Panics/coredump excluded — WASM doesn't support coredumps
MEMFAULT_PANICS_SRCS :=

MEMFAULT_METRICS_SRCS := \
	$(MEMFAULT_SDK)/components/metrics/src/memfault_metrics.c \
	$(MEMFAULT_SDK)/components/metrics/src/memfault_metrics_serializer.c \
	$(MEMFAULT_SDK)/components/metrics/src/memfault_metrics_reliability.c

MEMFAULT_HTTP_SRCS := \
	$(MEMFAULT_SDK)/components/http/src/memfault_http_utils.c \
	$(MEMFAULT_SDK)/components/http/src/memfault_http_client.c \
	$(MEMFAULT_SDK)/components/http/src/memfault_http_client_post_chunk.c

# Demo — exclude files with computed gotos (not supported in WASM)
MEMFAULT_DEMO_SRCS := \
	$(MEMFAULT_SDK)/components/demo/src/memfault_demo_shell.c \
	$(MEMFAULT_SDK)/components/demo/src/memfault_demo_shell_commands.c \
	$(MEMFAULT_SDK)/components/demo/src/memfault_demo_cli_drain_chunks.c \
	$(MEMFAULT_SDK)/components/demo/src/memfault_demo_cli_log.c

# memfault_platform_core.c excluded — we provide our own boot in
# memfault_coredump_storage_stub.c using consistent buffers
MEMFAULT_ZEPHYR_SRCS := \
	$(MEMFAULT_SDK)/ports/zephyr/common/memfault_platform_debug_log.c \
	$(MEMFAULT_SDK)/ports/zephyr/common/memfault_platform_lock.c \
	$(MEMFAULT_SDK)/ports/zephyr/common/memfault_platform_system_time.c \
	$(MEMFAULT_SDK)/ports/zephyr/common/memfault_zephyr_ram_regions.c \
	$(MEMFAULT_SDK)/ports/zephyr/common/metrics/memfault_platform_metrics.c

MEMFAULT_SRCS := $(MEMFAULT_CORE_SRCS) $(MEMFAULT_UTIL_SRCS) \
	$(MEMFAULT_PANICS_SRCS) $(MEMFAULT_METRICS_SRCS) \
	$(MEMFAULT_HTTP_SRCS) $(MEMFAULT_DEMO_SRCS) \
	$(MEMFAULT_ZEPHYR_SRCS)

# Note: These Zephyr files are EXCLUDED (replaced by shims above):
#   scripts/native_simulator/common/src/main.c -> nsi_main_emscripten.c
#   scripts/native_simulator/common/src/nsi_hw_scheduler.c -> nsi_hw_scheduler_emscripten.c
#   scripts/native_simulator/native/src/timer_model.c -> nsi_timer_model_emscripten.c
#   scripts/native_simulator/native/src/native_rtc.c -> (in timer model shim)
#   drivers/display/display_sdl_bottom.c -> display_sdl_bottom_emscripten.c
#   boards/native/common/sdl/sdl_events_bottom.c -> sdl_events_bottom_emscripten.c
#   drivers/console/posix_arch_console.c -> posix_arch_console_emscripten.c
#   subsys/logging/backends/log_backend_native_posix.c -> log_backend_emscripten.c

# ============================================================
# All sources
# ============================================================
ALL_SRCS := $(ZEPHYR_SRCS) $(APP_SRCS) $(SHIM_SRCS) $(MEMFAULT_SRCS)

# Generate unique object names by converting full paths to flat names
# e.g., /path/to/kernel/sem.c -> kernel_sem.o
src_to_obj = $(BUILD_DIR)/$(subst /,_,$(subst $(ZEPHYR_BASE)/,,$(subst $(PROJECT_DIR)/,,$(subst $(SHIM_DIR)/,shim_,$(1))))).o
ALL_OBJS := $(foreach s,$(ALL_SRCS),$(call src_to_obj,$(s:.c=)))

# ============================================================
# Build rules
# ============================================================
.PHONY: all clean serve

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Generate a compile rule for each source file
define compile_rule
$(call src_to_obj,$(1:.c=)): $(1) | $(BUILD_DIR)
	$$(EMCC) $$(CFLAGS) -c $$< -o $$@
endef
$(foreach s,$(ALL_SRCS),$(eval $(call compile_rule,$(s))))

# Link all objects into the final WASM output
$(TARGET): $(ALL_OBJS) | $(BUILD_DIR)
	$(EMCC) $(ALL_OBJS) $(LDFLAGS) -o $@
	cp -f $(abspath 10yearsofzephyr.png) $(BUILD_DIR)/ 2>/dev/null || true
	@echo ""
	@echo "=== Build complete ==="
	@echo "Output: $(TARGET)"
	@echo "Run: python3 serve.py 8080 $(BUILD_DIR)"

serve: $(TARGET)
	python3 serve.py 8080 $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)
