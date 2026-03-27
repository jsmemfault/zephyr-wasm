/*
 * Keyboard input shim for Emscripten/WASM.
 *
 * Provides a ring buffer that JS writes to (from keydown events)
 * and C reads from (polled from the Zephyr app).
 *
 * Uses Atomics for thread-safe access since the Zephyr app runs
 * on a worker thread while JS events fire on the main thread.
 */
#include <stdint.h>
#include <stdbool.h>
#include <emscripten.h>

#define KB_RING_SIZE 256

/* Ring buffer in shared WASM linear memory — accessible from both
 * the main thread (JS keyboard events) and worker threads (Zephyr). */
static volatile uint8_t kb_ring[KB_RING_SIZE];
static volatile uint32_t kb_head;  /* Written by JS (main thread) */
static volatile uint32_t kb_tail;  /* Read by C (worker thread) */

/* Notification callback — shell backend registers this so we can
 * wake the shell thread when new input arrives. */
typedef void (*kb_notify_fn)(void);
static volatile kb_notify_fn kb_notify_callback;

void keyboard_set_notify(kb_notify_fn fn)
{
    kb_notify_callback = fn;
}

/* Called from JavaScript to push a character into the ring buffer.
 * Exported so JS can call it via Module._keyboard_push_char(). */
EMSCRIPTEN_KEEPALIVE
void keyboard_push_char(uint8_t c)
{
    uint32_t next = (kb_head + 1) % KB_RING_SIZE;
    if (next != kb_tail) {  /* Not full */
        kb_ring[kb_head] = c;
        __atomic_store_n((uint32_t *)&kb_head, next, __ATOMIC_RELEASE);
    }
    /* Notify shell that input is available */
    kb_notify_fn fn = kb_notify_callback;
    if (fn) {
        fn();
    }
}

/* Called from C to read a character. Returns -1 if no input available. */
int keyboard_getchar(void)
{
    uint32_t tail = __atomic_load_n((uint32_t *)&kb_tail, __ATOMIC_ACQUIRE);
    uint32_t head = __atomic_load_n((uint32_t *)&kb_head, __ATOMIC_ACQUIRE);

    if (tail == head) {
        return -1;  /* Empty */
    }

    uint8_t c = kb_ring[tail];
    __atomic_store_n((uint32_t *)&kb_tail, (tail + 1) % KB_RING_SIZE,
                     __ATOMIC_RELEASE);
    return c;
}

/* Check if input is available without consuming it. */
bool keyboard_has_input(void)
{
    return __atomic_load_n((uint32_t *)&kb_head, __ATOMIC_ACQUIRE) !=
           __atomic_load_n((uint32_t *)&kb_tail, __ATOMIC_ACQUIRE);
}
