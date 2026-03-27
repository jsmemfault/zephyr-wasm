# Zephyr on WASM: Architecture Reference

How the FRST Cyberterminal firmware runs the same Zephyr RTOS codebase
on ESP32-S3 hardware, a native POSIX simulator, and in the browser via
WebAssembly — from a single codebase.

## Overview

```
ESP32-S3 (CONFIG_BT=y)          native_sim (CONFIG_BT=n)
├── main.c (BLE, LoRa, HW)     ├── main_sim.c (no BLE, stubs)
├── kbd_9p_client.c             ├── sdl_kbd_bottom.c (SDL input)
├── conn.c (BLE L2CAP)         ├── transport_tcp_client.c (TCP 9P)
└── HW drivers                 ├── lfs_image_data.S (.incbin LFS)
                                └── SDL display bottom layer
                                         │
                                         ▼
                                 WASM (Emscripten)
                                 ├── web/shim/ replacements
                                 ├── Canvas2D display
                                 ├── JS keyboard → ring buffer
                                 ├── localStorage flash
                                 └── WebSocket → TCP bridge
```

## Build Pipeline

### Step 1: Native Simulator Build (generates Kconfig artifacts)

```bash
west build -b native_sim/native/64 -d build_sim -p \
  -- -DCONF_FILE=prj_native_sim.conf
```

Key outputs:
- `build_sim/zephyr/include/generated/zephyr/autoconf.h` (Kconfig defines)
- `build_sim/compile_commands.json` (include paths)
- `build_sim/littlefs.bin` (3 MB LFS image from `skel/`)

### Step 2: LittleFS Image

```bash
python scripts/build_lfs_image.py --source skel --size 0x300000 \
  --output build_sim/littlefs.bin
```

### Step 3: Emscripten Compilation

```bash
source /path/to/emsdk/emsdk_env.sh
cd web && make clean && make -j$(nproc)
```

The `web/Makefile` compiles ~190 source files with `emcc`, replacing ~20
POSIX/HAL files with shims from `web/shim/`.

### Step 4: Serve with Required Headers

```bash
python3 web/serve.py 8080 build_wasm
```

Output: `frst_demo.{html,js,wasm,worker.js}`

## Key Problems and Solutions

### Problem 1: Linker Sections Don't Exist in WASM

Zephyr uses custom linker sections (`.init`, `.device_list`, etc.) for
boot-time iteration of init entries, device tables, and font registrations.
WASM's `wasm-ld` doesn't support custom linker scripts.

**Solution: Constructor-based registration**

File: `web/shim/emscripten_init_override.h` (force-included before all sources)

```c
/* Sentinel approach: all boundary symbols point to same address */
extern const struct init_entry __init_start[]
    __asm__("__emscripten_init_sentinel");
extern const struct init_entry __init_end[]
    __asm__("__emscripten_init_sentinel");
/* Zephyr's for (e = start; e < end; e++) iterates 0 times */

/* Override STRUCT_SECTION_ITERABLE to use constructors */
#define SYS_INIT_NAMED(fn, ...) \
    static void __attribute__((constructor)) \
    __emscripten_reg_##fn(void) { \
        __emscripten_register_init(...); \
    }
```

Constructor functions populate a runtime registry. Boot sequence dispatches
registered init functions by level/priority.

### Problem 2: Heap Initialization

`K_HEAP_DEFINE` registers heaps via linker sections (emptied by sentinels).

**Solution: Manual heap init**

File: `web/shim/emscripten_init_hooks.c`

```c
void soc_early_init_hook(void)
{
    k_heap_init(&_system_heap, _system_heap_mem, K_HEAP_MEM_POOL_SIZE);
    /* Then dispatch constructor-registered init entries */
    for (int i = 0; i < registry_count; i++) {
        if (registry[i].level == INIT_LEVEL_PRE_KERNEL_1) {
            registry[i].entry->fn();
        }
    }
}
```

### Problem 3: Display Rendering Must Be on Main Thread

Canvas2D and DOM can only be accessed from the browser main thread.
Zephyr kernel runs on a Web Worker thread (via `-sPROXY_TO_PTHREAD`).

**Solution: MAIN_THREAD_EM_ASM callbacks**

File: `web/shim/zephyr/display_sdl_bottom_emscripten.c`

```c
void sdl_display_write_bottom(uint16_t height, uint16_t width, ...)
{
    /* Copy region to ARGB framebuffer in WASM memory */
    memcpy(&framebuffer[...], buf, ...);

    /* Blit to canvas from main browser thread */
    MAIN_THREAD_EM_ASM({
        var ctx = Module._displayCtx;
        var imgData = ctx.createImageData(w, h);
        var dst32 = new Uint32Array(imgData.data.buffer);
        var src32 = new Uint32Array(HEAPU8.buffer, $0, w * h);
        for (var i = 0; i < w * h; i++) {
            var p = src32[i];
            /* ARGB -> RGBA byte swap */
            dst32[i] = (p & 0xFF00FF00) |
                       ((p & 0x00FF0000) >>> 16) |
                       ((p & 0x000000FF) << 16);
        }
        ctx.putImageData(imgData, 0, 0);
    }, framebuffer);
}
```

### Problem 4: Keyboard Input Across Threads

Browser DOM events fire on the main thread. Zephyr kernel needs them on
the worker thread.

**Solution: Lock-free ring buffer with Atomics**

File: `web/shim/zephyr/sdl_kbd_bottom_emscripten.c`

```c
struct sdl_kbd_ring {
    uint8_t buf[64];
    volatile int head;   /* offset 64 */
    volatile int tail;   /* offset 68 */
};

/* JavaScript (main thread): */
MAIN_THREAD_EM_ASM({
    var ringPtr = $0;
    function ringPut(c) {
        var head = Atomics.load(HEAP32, (ringPtr + 64) >> 2);
        var next = (head + 1) % 64;
        var tail = Atomics.load(HEAP32, (ringPtr + 68) >> 2);
        if (next === tail) return;  /* Full */
        HEAPU8[ringPtr + head] = c;
        Atomics.store(HEAP32, (ringPtr + 64) >> 2, next);
    }
    canvas.addEventListener('keydown', function(e) {
        switch (e.key) {
            case 'ArrowUp': ringPutStr('\x1b[A'); break;
            /* ... */
        }
    });
}, ring);

/* C (worker thread): drains every 16ms */
while ((ch = sdl_kbd_ring_get(&ring)) >= 0) {
    dev_cons_input((char)ch);
}
```

### Problem 5: Persistent Storage

WASM memory is ephemeral. NVS settings and LittleFS files are lost on reload.

**Solution: localStorage-backed flash simulator**

File: `web/shim/zephyr/flash_simulator_emscripten.c`

- `malloc`-backed flash memory initialized from bundled LFS image
- On write: non-erased 4KB pages saved to localStorage as base64 JSON
- On load: localStorage restored into flash memory
- 1000ms debounce to avoid thrashing
- Sparse storage (only non-erased pages stored)

### Problem 6: LittleFS Image Bundling

WASM has no host filesystem. Application needs pre-populated files
(pForth dictionary, Z-machine stories, config scripts, etc.).

**Solution: Assembly .incbin**

File: `src/lfs_image_data.S`

```asm
.section .rodata
.align 4
.global lfs_image_data
lfs_image_data:
    .incbin "littlefs.bin"    /* 3 MB LittleFS image from skel/ */
lfs_image_data_end:
.global lfs_image_data_size
.align 4
lfs_image_data_size:
    .int (lfs_image_data_end - lfs_image_data)
```

Generated by `scripts/build_lfs_image.py` from `skel/` directory tree.

### Problem 7: Networking

**Solution: WebSocket bridge**

File: `web/shim/zephyr/zsock_emscripten.c`

`zsock_*` calls go through a POSIX socket shim that bridges to WebSocket.
A **WebSockify** proxy on the server converts WebSocket <-> TCP:

```bash
websockify 9P_PORT:localhost:564  # WebSocket -> TCP 9P
```

On native_sim, `zsock_*` maps to host BSD sockets directly (via NSOS).
**Important:** Must use `ZSOCK_MSG_DONTWAIT` + EAGAIN retry — blocking
mode deadlocks with NSOS poll mechanism.

## Threading Model

```
Browser Main Thread                 Web Worker Thread (Zephyr kernel)
+---------------------------+      +-------------------------------+
| HTML canvas element       |      | Zephyr scheduler & kernel     |
| DOM event listeners (kbd) |<---->| Terminal CFB buffer writes     |
| Canvas2D context          | ring | 9P server & shell             |
| localStorage access       | buf  | File I/O (LFS, NVS)          |
+---------------------------+      | Socket operations (zsock_*)   |
                                   +-------------------------------+
```

- `-sPROXY_TO_PTHREAD` runs C `main()` on a worker
- `MAIN_THREAD_EM_ASM()` for callbacks to main thread (display, storage)
- Ring buffer + `Atomics` for keyboard input (main -> worker)
- No blocking on main thread — all I/O on worker

## Emscripten Link Flags

```
-sPROXY_TO_PTHREAD=1        # Kernel runs on Web Worker
-sUSE_SDL=2                 # SDL2 emulated (Canvas2D actually used)
-sALLOW_MEMORY_GROWTH=1     # Dynamic memory growth
-sINITIAL_MEMORY=67108864   # 64 MB initial heap
-sPTHREAD_POOL_SIZE=8       # Up to 8 worker threads
-sEXIT_RUNTIME=0            # Don't exit when main() returns
-sFORCE_FILESYSTEM=1        # Emscripten filesystem support
```

## Required HTTP Headers

SharedArrayBuffer (needed for pthreads) requires:

```
Cross-Origin-Opener-Policy: same-origin
Cross-Origin-Embedder-Policy: require-corp
```

`python3 -m http.server` does NOT send these. Use `web/serve.py`.

## Shim File Reference

| Shim | Replaces | Purpose |
|------|----------|---------|
| `emscripten_init_override.h` | (force-included) | Linker section -> constructor redirect |
| `emscripten_init_hooks.c` | statics_init | Manual heap + init dispatch |
| `emscripten_cfb_fonts.c` | (none) | Constructor-register CFB fonts |
| `nsi_main_emscripten.c` | NSI main | Entry point (no signals) |
| `nsi_hw_scheduler_emscripten.c` | nsi_hw_scheduler | Event scheduler |
| `nsi_timer_model_emscripten.c` | timer_model | `emscripten_get_now()` timers |
| `nsi_native_rtc_emscripten.c` | native_rtc | Wall clock via `Date.now()` |
| `nsi_sections_emscripten.c` | (none) | Constructor-based HW event registration |
| `display_sdl_bottom_emscripten.c` | display_sdl_bottom | Canvas2D rendering |
| `sdl_kbd_bottom_emscripten.c` | sdl_kbd_bottom | JS keyboard -> ring buffer |
| `flash_simulator_emscripten.c` | flash_simulator | malloc + localStorage |
| `zsock_emscripten.c` | (new) | WebSocket socket shim |
| `entropy_emscripten.c` | entropy driver | `getentropy()` (Emscripten) |
| `uart_native_emscripten.c` | uart_native | No-op (SDL keyboard used) |
| `posix_arch_console_emscripten.c` | posix_arch_console | Console hook |
| `log_backend_emscripten.c` | log_backend_uart | Logging backend |

## CMakeLists.txt Conditional Compilation

```cmake
if(CONFIG_BT)
    # Full ESP32 build
    target_sources(app PRIVATE src/main.c src/kbd_9p_client.c ...)
else()
    # Simulator build (native_sim + WASM)
    target_sources(app PRIVATE src/main_sim.c)
    target_sources(app PRIVATE src/lfs_image_data.S)

    if(CONFIG_NINEP_CLIENT)
        target_sources(app PRIVATE
            src/transport_tcp_client.c src/conn_tcp.c)
    endif()

    if(CONFIG_SDL_DISPLAY)
        target_sources(native_simulator INTERFACE src/sdl_kbd_bottom.c)
    endif()
endif()
```

## Key Design Insight

Any Zephyr application can run in the browser if you:

1. Replace ~20 POSIX/HAL files with Emscripten shims
2. Redirect linker sections to `__attribute__((constructor))` functions
3. Bridge display/input/storage through `MAIN_THREAD_EM_ASM`
4. Use `-sPROXY_TO_PTHREAD` for the kernel thread
5. Serve with COOP/COEP headers for SharedArrayBuffer

The application code (shell, 9P server, terminal, file I/O) requires
zero changes between ESP32, native_sim, and WASM targets.

