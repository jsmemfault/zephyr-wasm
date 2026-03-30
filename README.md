# wefault-zephyr-wasm

**Zephyr RTOS running in your browser via WebAssembly.**

A real Zephyr kernel — scheduler, threads, timers, shell, CFB display, and Memfault SDK — compiled to 151KB of WASM and running in a browser tab.

## Quick Start

```bash
# 1. Generate Zephyr build artifacts (needs Docker)
./scripts/docker_build.sh

# 2. Build WASM
cd web && make

# 3. Serve (with Memfault chunk proxy)
MEMFAULT_PROJECT_KEY=your_key_here python3 serve.py 8080 ../build_wasm

# 4. Open http://localhost:8080/wefault.html
```

## What's Running

- **Zephyr RTOS v4.1** — real kernel, not a simulation
- **80x25 CFB terminal** on 800x400 HTML5 Canvas
- **JetBrains Mono** bitmap font rasterized from TTF
- **Full Zephyr shell** — `help`, `kernel version`, `kernel threads`, `device list`
- **Memfault Firmware SDK** — heartbeats, reboot tracking, chunk export
- **Keyboard input** via SharedArrayBuffer ring buffer

## Architecture

**Two-step build:**

1. `docker_build.sh` runs `west build -b native_sim/native/64` in Linux Docker to generate `autoconf.h`, `devicetree_generated.h`, and compile metadata
2. `web/Makefile` compiles ~100 Zephyr sources directly with `emcc`, replacing ~20 POSIX/HAL files with 14 custom shims

**Key WASM adaptations:**

| Challenge | Solution |
|-----------|----------|
| ELF linker sections | `STRUCT_SECTION_ITERABLE` overridden to pointer-based arrays |
| `SYS_INIT` / device init | Manual init from `main()` + constructor registration |
| SDL display thread | Threadless display driver calling Canvas2D directly |
| POSIX thread emulator | `PROXY_TO_PTHREAD` + `posix_is_cpu_running` bypass |
| NSI HW event sections | `NSI_HW_EVENT` macro → `__attribute__((constructor))` |
| Memfault HTTP transport | `fetch()` → same-origin Python proxy → `chunks.memfault.com` |

## Project Structure

```
src/
  main.c                    # CFB terminal app
  cfb_font_jetbrains.c      # JetBrains Mono 10x16 bitmap font
web/
  Makefile                  # Standalone emcc build (~100 Zephyr sources)
  shell.html                # Emscripten HTML shell with Nordic-styled UI
  serve.py                  # HTTP server with COOP/COEP + Memfault proxy
  shim/
    nsi_main_emscripten.c           # NSI entry point (boots kernel)
    nsi_hw_scheduler_emscripten.c   # HW event loop
    nsi_timer_model_emscripten.c    # Timer using emscripten_get_now()
    display_sdl_emscripten.c        # Threadless SDL display driver
    display_sdl_bottom_emscripten.c # Canvas2D renderer
    nsi_sections_emscripten.c       # Linker section sentinels + arrays
    emscripten_sections_override.h  # Macro overrides for sections/init
    shell_wasm.c                    # Zephyr shell backend for browser
    keyboard_emscripten.c           # JS keydown → ring buffer → C
    memfault_platform_http_wasm.c   # Memfault chunk transport via fetch
    memfault_shell_wasm.c           # mflt shell commands
    irq_handler_emscripten.c        # IRQ handler without thread check
    ...
docker/
  Dockerfile                # Linux/amd64 for native_sim build
  build_native_sim.sh       # Generates build artifacts
scripts/
  docker_build.sh           # Host-side Docker orchestration
  ttf_to_cfb_font.py        # TTF → CFB VPACKED bitmap converter
```

## Shell Commands

```
help                    # List all commands
kernel version          # Zephyr version
kernel uptime           # System uptime
kernel threads          # Thread list
device list             # Registered devices
mflt heartbeat          # Trigger Memfault heartbeat
mflt post_chunks        # Send chunks to Memfault cloud
mflt export             # Export chunks as base64 (clipboard)
mflt device_info        # Show device identity
cfb get_fonts           # List available fonts
```

## Requirements

- **Docker** (for native_sim artifact generation)
- **Emscripten** (`brew install emscripten` or equivalent)
- **Zephyr** checkout at `~/zephyrproject/zephyr`
- **Memfault SDK** at `~/zephyrproject/modules/lib/memfault-firmware-sdk`
- **Python 3** (for serve.py)

## License

Application code: Apache-2.0
JetBrains Mono font: OFL-1.1
Zephyr RTOS: Apache-2.0
Memfault SDK: Memfault License
