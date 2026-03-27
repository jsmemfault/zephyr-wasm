/*
 * Emscripten replacement for sdl_events_bottom.c
 * Browser events handled via JS, not SDL polling.
 */
#include <stdbool.h>

int sdl_handle_pending_events(void)
{
    /* No SDL event polling in WASM - events come from JS */
    return 0;
}

int sdl_init_video(void)
{
    /* Canvas already set up by display init */
    return 0;
}

const char *sdl_get_error(void)
{
    return "";
}

void sdl_quit(void)
{
    /* No-op */
}
