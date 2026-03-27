/*
 * Emscripten replacement for display_sdl_bottom.c
 * Renders to HTML5 Canvas2D via MAIN_THREAD_EM_ASM.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/threading.h>
#endif

#include "display_sdl_bottom.h"

/* Static framebuffer in WASM linear memory */
static uint32_t *framebuffer;
static uint16_t fb_width, fb_height;

int sdl_display_init_bottom(uint16_t height, uint16_t width, uint16_t zoom_pct,
                            bool use_accelerator, void **window,
                            const void *window_user_data,
                            void **renderer, void **mutex, void **texture,
                            void **read_texture, void **background_texture,
                            uint32_t transparency_grid_color1,
                            uint32_t transparency_grid_color2,
                            uint16_t transparency_grid_cell_size)
{
    (void)zoom_pct;
    (void)use_accelerator;
    (void)window_user_data;
    (void)transparency_grid_color1;
    (void)transparency_grid_color2;
    (void)transparency_grid_cell_size;

    fb_width = width;
    fb_height = height;
    framebuffer = calloc(width * height, sizeof(uint32_t));
    if (!framebuffer) {
        printf("Failed to allocate framebuffer: %d x %d x 4 = %d bytes\n",
               width, height, width * height * 4);
        return -1;
    }
    printf("Framebuffer allocated: %p (%d x %d)\n", framebuffer, width, height);

    /* Set up canvas on the main thread */
#ifdef __EMSCRIPTEN__
    MAIN_THREAD_EM_ASM({
        var canvas = document.getElementById('canvas');
        if (!canvas) {
            canvas = document.createElement('canvas');
            canvas.id = 'canvas';
            document.body.appendChild(canvas);
        }
        canvas.width = $0;
        canvas.height = $1;
        Module._displayCtx = canvas.getContext('2d');
        Module._displayWidth = $0;
        Module._displayHeight = $1;
        console.log('Canvas initialized: ' + $0 + 'x' + $1);
    }, width, height);
#endif

    /* Set dummy pointers so callers don't see NULL */
    *window = (void *)1;
    *renderer = (void *)1;
    *mutex = (void *)1;
    *texture = (void *)1;
    *read_texture = (void *)1;
    *background_texture = (void *)1;

    return 0;
}

void sdl_display_write_bottom(const uint16_t height, const uint16_t width,
                              const uint16_t x, const uint16_t y,
                              void *renderer, void *mutex, void *texture,
                              void *background_texture, uint8_t *buf,
                              bool display_on, bool frame_incomplete)
{
    (void)renderer;
    (void)mutex;
    (void)texture;
    (void)background_texture;

    if (!framebuffer || !buf) {
        return;
    }

    /* Copy region into our framebuffer (ARGB format from Zephyr) */
    uint32_t *src = (uint32_t *)buf;
    for (int row = 0; row < height; row++) {
        int dst_y = y + row;
        if (dst_y >= fb_height) break;
        for (int col = 0; col < width; col++) {
            int dst_x = x + col;
            if (dst_x >= fb_width) break;
            framebuffer[dst_y * fb_width + dst_x] = src[row * width + col];
        }
    }

    if (display_on && !frame_incomplete) {
        /* Blit full framebuffer to canvas on main thread */
#ifdef __EMSCRIPTEN__
        MAIN_THREAD_EM_ASM({
            var ctx = Module._displayCtx;
            if (!ctx) return;
            var w = Module._displayWidth;
            var h = Module._displayHeight;
            var imgData = ctx.createImageData(w, h);
            var src32 = new Uint32Array(HEAPU8.buffer, $0, w * h);
            var dst = new Uint8Array(imgData.data.buffer);
            for (var i = 0; i < w * h; i++) {
                var p = src32[i];
                /* ARGB -> RGBA */
                var off = i * 4;
                dst[off + 0] = (p >> 16) & 0xFF; /* R */
                dst[off + 1] = (p >> 8) & 0xFF;  /* G */
                dst[off + 2] = p & 0xFF;          /* B */
                dst[off + 3] = (p >> 24) & 0xFF;  /* A */
            }
            ctx.putImageData(imgData, 0, 0);
        }, framebuffer);
#endif
    }
}

int sdl_display_read_bottom(const uint16_t height, const uint16_t width,
                            const uint16_t x, const uint16_t y,
                            void *renderer, void *buf, uint16_t pitch,
                            void *mutex, void *texture, void *read_texture)
{
    (void)renderer;
    (void)pitch;
    (void)mutex;
    (void)texture;
    (void)read_texture;

    if (!framebuffer || !buf) {
        return -1;
    }

    uint32_t *dst = (uint32_t *)buf;
    for (int row = 0; row < height; row++) {
        int src_y = y + row;
        if (src_y >= fb_height) break;
        for (int col = 0; col < width; col++) {
            int src_x = x + col;
            if (src_x >= fb_width) break;
            dst[row * width + col] = framebuffer[src_y * fb_width + src_x];
        }
    }
    return 0;
}

void sdl_display_blanking_off_bottom(void *renderer, void *texture,
                                     void *background_texture)
{
    (void)renderer;
    (void)texture;
    (void)background_texture;

    /* Redraw the framebuffer */
    if (framebuffer) {
#ifdef __EMSCRIPTEN__
        MAIN_THREAD_EM_ASM({
            var ctx = Module._displayCtx;
            if (!ctx) return;
            var w = Module._displayWidth;
            var h = Module._displayHeight;
            var imgData = ctx.createImageData(w, h);
            var src32 = new Uint32Array(HEAPU8.buffer, $0, w * h);
            var dst = new Uint8Array(imgData.data.buffer);
            for (var i = 0; i < w * h; i++) {
                var p = src32[i];
                var off = i * 4;
                dst[off + 0] = (p >> 16) & 0xFF;
                dst[off + 1] = (p >> 8) & 0xFF;
                dst[off + 2] = p & 0xFF;
                dst[off + 3] = (p >> 24) & 0xFF;
            }
            ctx.putImageData(imgData, 0, 0);
        }, framebuffer);
#endif
    }
}

void sdl_display_blanking_on_bottom(void *renderer)
{
    (void)renderer;
#ifdef __EMSCRIPTEN__
    MAIN_THREAD_EM_ASM({
        var ctx = Module._displayCtx;
        if (!ctx) return;
        ctx.fillStyle = 'black';
        ctx.fillRect(0, 0, Module._displayWidth, Module._displayHeight);
    });
#endif
}

void sdl_display_cleanup_bottom(void **window, void **renderer, void **mutex,
                                void **texture, void **read_texture,
                                void **background_texture)
{
    *window = NULL;
    *renderer = NULL;
    *mutex = NULL;
    *texture = NULL;
    *read_texture = NULL;
    *background_texture = NULL;

    if (framebuffer) {
        free(framebuffer);
        framebuffer = NULL;
    }
}
