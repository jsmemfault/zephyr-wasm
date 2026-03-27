/*
 * Emscripten replacement for log_backend_native_posix.c
 * Routes Zephyr log output to browser console.
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log_backend.h>
#include <zephyr/logging/log_output.h>
#include <zephyr/logging/log_backend_std.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static uint8_t log_output_buf[256];

static int log_output_func(uint8_t *buf, size_t size, void *ctx)
{
    (void)ctx;
#ifdef __EMSCRIPTEN__
    /* Write to browser console character by character */
    for (size_t i = 0; i < size; i++) {
        putchar(buf[i]);
    }
#endif
    return (int)size;
}

LOG_OUTPUT_DEFINE(log_output, log_output_func, log_output_buf,
                  sizeof(log_output_buf));

static void process(const struct log_backend *const backend,
                    union log_msg_generic *msg)
{
    (void)backend;
    log_format_func_t log_output_func =
        log_format_func_t_get(LOG_OUTPUT_TEXT);
    log_output_func(&log_output, &msg->log, log_backend_std_get_flags());
}

static void panic(const struct log_backend *const backend)
{
    (void)backend;
    log_backend_std_panic(&log_output);
}

static void init_backend(const struct log_backend *const backend)
{
    (void)backend;
}

static const struct log_backend_api log_backend_emscripten_api = {
    .process = process,
    .panic = panic,
    .init = init_backend,
};

LOG_BACKEND_DEFINE(log_backend_emscripten, log_backend_emscripten_api, true);
