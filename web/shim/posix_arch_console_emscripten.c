/*
 * Emscripten replacement for posix_arch_console.c
 * Routes printk/stdout to emscripten_log / console.log.
 */
#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/sys/printk-hooks.h>
#include <zephyr/sys/libc-hooks.h>
#include <stdio.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define CONSOLE_BUF_SIZE 256
static char console_buf[CONSOLE_BUF_SIZE];
static int console_buf_pos;

static void flush_console(void)
{
    if (console_buf_pos > 0) {
        console_buf[console_buf_pos] = '\0';
#ifdef __EMSCRIPTEN__
        emscripten_log(EM_LOG_CONSOLE, "%s", console_buf);
#else
        fputs(console_buf, stdout);
#endif
        console_buf_pos = 0;
    }
}

static int print_char(int c)
{
    if (c == '\n' || console_buf_pos >= CONSOLE_BUF_SIZE - 1) {
        console_buf[console_buf_pos++] = (char)c;
        flush_console();
    } else {
        console_buf[console_buf_pos++] = (char)c;
    }
    return c;
}

void posix_flush_stdout(void)
{
    flush_console();
}

static int posix_arch_console_init(void)
{
    __printk_hook_install(print_char);
    __stdout_hook_install(print_char);
    return 0;
}

SYS_INIT(posix_arch_console_init, PRE_KERNEL_1, 0);
