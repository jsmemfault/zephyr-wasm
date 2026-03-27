# wefault Zephyr WASM - Build System
#
# Targets:
#   native   - Build for native_sim (standard Zephyr build, runs on host)
#   wasm     - Build for WASM via emscripten (browser deployment)
#   run      - Build and run native_sim binary
#   serve    - Serve the WASM build via a local HTTP server
#   clean    - Clean all build artifacts

ZEPHYR_BASE ?= $(HOME)/zephyrproject/zephyr
BOARD       ?= native_sim
BUILD_DIR   := build
WASM_BUILD  := build_wasm
WEB_DIR     := web

# Emscripten settings
EMSDK       ?= $(HOME)/emsdk
EMCC        := emcc

.PHONY: all native wasm run serve clean clean_native clean_wasm

all: native

# ============================================================
# Native build (standard Zephyr west build)
# ============================================================
native:
	west build -b $(BOARD) -d $(BUILD_DIR) .

run: native
	$(BUILD_DIR)/zephyr/zephyr.exe

# ============================================================
# WASM / Emscripten build
#
# Strategy: We override the native_simulator's compiler toolchain
# to use emcc, then link everything into a WASM module.
#
# This works because native_sim already compiles Zephyr as a
# host-architecture binary. Emscripten's emcc is a drop-in
# replacement for gcc when targeting WASM.
# ============================================================
wasm:
	@echo "=== Building Zephyr for native_sim with Emscripten ==="
	@mkdir -p $(WASM_BUILD)
	# Step 1: Do a normal west build to generate all Zephyr sources,
	# headers, and the kernel ELF. We need the build system to
	# process Kconfig, devicetree, etc.
	west build -b $(BOARD) -d $(WASM_BUILD)/zephyr_build . -- \
		-DCONFIG_NATIVE_APPLICATION=y
	# Step 2: Re-link the native simulator runner + Zephyr kernel
	# using emcc instead of gcc to produce WASM output.
	# We invoke the NSI Makefile with emscripten overrides.
	$(MAKE) -f $(ZEPHYR_BASE)/scripts/native_simulator/Makefile \
		link_with_esw \
		NSI_CC="$(EMCC)" \
		NSI_LINKER="$(EMCC)" \
		NSI_AR="emar" \
		NSI_OBJCOPY="true" \
		NSI_ARCH="" \
		NSI_COVERAGE="" \
		NSI_BUILD_PATH="$(WASM_BUILD)/nsi" \
		NSI_PATH="$(ZEPHYR_BASE)/scripts/native_simulator/" \
		NSI_NATIVE=1 \
		NSI_EXE="$(WASM_BUILD)/wefault.html" \
		NSI_EMBEDDED_CPU_SW="$(WASM_BUILD)/zephyr_build/zephyr/zephyr.elf" \
		NSI_EXTRA_SRCS="$(shell cat $(WASM_BUILD)/zephyr_build/zephyr/NSI/nsi_config 2>/dev/null | grep NSI_EXTRA_SRCS | cut -d= -f2-)" \
		NSI_LINK_OPTIONS="-s USE_SDL=2 -s ASYNCIFY -s ALLOW_MEMORY_GROWTH=1 --shell-file $(WEB_DIR)/shell.html" \
		NSI_BUILD_OPTIONS="-s USE_SDL=2" \
		NSI_CPPFLAGS="-D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=600"
	@echo "=== WASM build complete ==="
	@echo "Output: $(WASM_BUILD)/wefault.html"

# Alternative: manual emcc invocation for simpler iteration
wasm_simple:
	@echo "=== Simple WASM build (re-link only) ==="
	@if [ ! -d "$(BUILD_DIR)" ]; then \
		echo "Error: Run 'make native' first to generate Zephyr build artifacts"; \
		exit 1; \
	fi
	@mkdir -p $(WASM_BUILD)
	# Extract source list and include paths from the native build,
	# then recompile everything with emcc
	$(EMCC) \
		-s USE_SDL=2 \
		-s ASYNCIFY \
		-s ALLOW_MEMORY_GROWTH=1 \
		-s INITIAL_MEMORY=67108864 \
		-s EXIT_RUNTIME=0 \
		--shell-file $(WEB_DIR)/shell.html \
		-I$(ZEPHYR_BASE)/include \
		-I$(BUILD_DIR)/zephyr/include/generated \
		-o $(WASM_BUILD)/wefault.html \
		$(BUILD_DIR)/zephyr/zephyr.elf
	@echo "Output: $(WASM_BUILD)/wefault.html"

# ============================================================
# Development server
# ============================================================
serve:
	@echo "Serving WASM build at http://localhost:8080"
	cd $(WASM_BUILD) && python3 -m http.server 8080

# ============================================================
# Clean
# ============================================================
clean_native:
	rm -rf $(BUILD_DIR)

clean_wasm:
	rm -rf $(WASM_BUILD)

clean: clean_native clean_wasm
