/*
 * Override Zephyr's STRUCT_SECTION_ITERABLE and iteration macros for WASM.
 *
 * WASM doesn't support custom linker sections, so we:
 * 1. Make STRUCT_SECTION_ITERABLE not use sections or static
 * 2. Redefine iteration macros to use pointer-based start/end
 *    (pointers set up by nsi_sections_emscripten.c constructors)
 *
 * This header is force-included via -include in the Makefile.
 */
#ifndef EMSCRIPTEN_SECTIONS_OVERRIDE_H
#define EMSCRIPTEN_SECTIONS_OVERRIDE_H

#ifdef __EMSCRIPTEN__

/* First, include the real header so we get all base definitions */
#include <zephyr/sys/iterable_sections.h>

/* Override STRUCT_SECTION_ITERABLE to drop static and section attrs */
#undef STRUCT_SECTION_ITERABLE_ALTERNATE
#define STRUCT_SECTION_ITERABLE_ALTERNATE(secname, struct_type, varname) \
    __attribute__((__used__)) struct struct_type varname

#undef STRUCT_SECTION_ITERABLE
#define STRUCT_SECTION_ITERABLE(struct_type, varname) \
    STRUCT_SECTION_ITERABLE_ALTERNATE(struct_type, struct_type, varname)

#undef STRUCT_SECTION_ITERABLE_ARRAY_ALTERNATE
#define STRUCT_SECTION_ITERABLE_ARRAY_ALTERNATE(secname, struct_type, varname, size) \
    __attribute__((__used__)) struct struct_type varname[size]

#undef STRUCT_SECTION_ITERABLE_ARRAY
#define STRUCT_SECTION_ITERABLE_ARRAY(struct_type, varname, size) \
    STRUCT_SECTION_ITERABLE_ARRAY_ALTERNATE(struct_type, struct_type, varname, size)

#undef STRUCT_SECTION_ITERABLE_NAMED
#define STRUCT_SECTION_ITERABLE_NAMED(struct_type, name, varname) \
    __attribute__((__used__)) struct struct_type varname

#undef STRUCT_SECTION_ITERABLE_NAMED_ALTERNATE
#define STRUCT_SECTION_ITERABLE_NAMED_ALTERNATE(struct_type, secname, name, varname) \
    __attribute__((__used__)) struct struct_type varname

/*
 * Override iteration macros to use extern pointer symbols instead of
 * extern array symbols. This lets nsi_sections_emscripten.c define
 * _TYPE_list_start and _TYPE_list_end as pointers to contiguous storage.
 */
#undef TYPE_SECTION_START_EXTERN
#define TYPE_SECTION_START_EXTERN(type, secname) \
    extern type *_CONCAT(_##secname, _list_start)

#undef TYPE_SECTION_END_EXTERN
#define TYPE_SECTION_END_EXTERN(type, secname) \
    extern type *_CONCAT(_##secname, _list_end)

#undef TYPE_SECTION_START
#define TYPE_SECTION_START(secname) _CONCAT(_##secname, _list_start)

#undef TYPE_SECTION_END
#define TYPE_SECTION_END(secname) _CONCAT(_##secname, _list_end)

#undef TYPE_SECTION_FOREACH
#define TYPE_SECTION_FOREACH(type, secname, iterator)              \
    TYPE_SECTION_START_EXTERN(type, secname);                      \
    TYPE_SECTION_END_EXTERN(type, secname);                        \
    for (type *iterator = TYPE_SECTION_START(secname);             \
         iterator < TYPE_SECTION_END(secname);                     \
         iterator++)

#undef TYPE_SECTION_GET
#define TYPE_SECTION_GET(type, secname, i, dst) do {               \
    TYPE_SECTION_START_EXTERN(type, secname);                      \
    *(dst) = &TYPE_SECTION_START(secname)[i];                      \
} while (0)

#undef TYPE_SECTION_COUNT
#define TYPE_SECTION_COUNT(type, secname, dst) do {                \
    TYPE_SECTION_START_EXTERN(type, secname);                      \
    TYPE_SECTION_END_EXTERN(type, secname);                        \
    *(dst) = ((uintptr_t)TYPE_SECTION_END(secname) -              \
              (uintptr_t)TYPE_SECTION_START(secname)) / sizeof(type); \
} while (0)

/*
 * Override specific DEFINE macros that prepend 'static' before
 * STRUCT_SECTION_ITERABLE, preventing external visibility.
 */

/* CFB fonts */
#include <zephyr/display/cfb.h>
#undef FONT_ENTRY_DEFINE
#define FONT_ENTRY_DEFINE(_name, _width, _height, _caps, _data, _fc, _lc) \
    const STRUCT_SECTION_ITERABLE(cfb_font, _name) = {                    \
        .data = _data,                                                     \
        .caps = _caps,                                                     \
        .width = _width,                                                   \
        .height = _height,                                                 \
        .first_char = _fc,                                                 \
        .last_char = _lc,                                                  \
    }

/* Log backends */
#include <zephyr/logging/log_backend.h>
#undef LOG_BACKEND_DEFINE
#define LOG_BACKEND_DEFINE(_name, _api, _autostart, ...)                   \
    static struct log_backend_control_block UTIL_CAT(backend_cb_, _name) = \
    {                                                                      \
        COND_CODE_0(NUM_VA_ARGS_LESS_1(_, ##__VA_ARGS__),                 \
                    (), (.ctx = __VA_ARGS__,))                             \
        .id = 0,                                                           \
        .active = false,                                                   \
    };                                                                     \
    const STRUCT_SECTION_ITERABLE(log_backend, _name) =                    \
    {                                                                      \
        .api = &_api,                                                      \
        .cb = &UTIL_CAT(backend_cb_, _name),                              \
        .name = STRINGIFY(_name),                                          \
        .autostart = _autostart                                            \
    }

/*
 * Override TYPE_SECTION_ITERABLE to drop the section attribute.
 * The variable placement (__in_section) is ignored by WASM anyway,
 * but we redefine it to ensure consistency.
 */
#undef TYPE_SECTION_ITERABLE
#define TYPE_SECTION_ITERABLE(type, varname, secname, section_postfix) \
    __attribute__((__used__)) type varname

/*
 * Override NSI_HW_EVENT to use runtime registration instead of
 * linker sections. We must include the original header first to get
 * its dependencies, then set the include guard so it can't redefine
 * our override when irq_ctrl.c #includes it later.
 */
#include "nsi_hws_models_if.h"
/* Now prevent nsi_hws_models_if.h from being included again */
#undef NSI_HW_EVENT
#define NSI_HW_EVENT(t, fn, prio)                                          \
    __attribute__((constructor(250)))                                        \
    static void UTIL_CAT(_nsi_hw_event_register_, fn)(void) {              \
        extern void emscripten_register_hw_event(uint64_t *timer,          \
                                                  void (*callback)(void),  \
                                                  int p);                  \
        emscripten_register_hw_event(&t, fn, prio);                        \
    }

/* Shell commands — drop static so we can reference them from sections shim */
#include <zephyr/shell/shell.h>
#undef SHELL_CMD_ARG_REGISTER
#define SHELL_CMD_ARG_REGISTER(syntax, subcmd, help, handler,              \
                               mandatory, optional)                        \
    static const struct shell_static_entry UTIL_CAT(_shell_, syntax) =     \
    SHELL_CMD_ARG(syntax, subcmd, help, handler, mandatory, optional);     \
    const TYPE_SECTION_ITERABLE(union shell_cmd_entry,                     \
        UTIL_CAT(shell_cmd_, syntax), shell_root_cmds,                     \
        UTIL_CAT(shell_cmd_, syntax)                                       \
    ) = {                                                                  \
        .entry = &UTIL_CAT(_shell_, syntax)                                \
    }

/* Override nsif_cpu0_irq_raised_from_sw — the original checks
 * posix_is_cpu_running() and crashes if called from "wrong" thread.
 * In WASM all threads are concurrent pthreads, so the check is invalid. */
#define nsif_cpu0_irq_raised_from_sw nsif_cpu0_irq_raised_from_sw_original

/*
 * Rename main() -> app_main() globally so that:
 * - src/main.c defines app_main() instead of main()
 * - kernel/init.c bg_thread_main calls app_main() instead of main()
 * - kernel/main_weak.c defines a weak app_main()
 * - nsi_main_emscripten.c #undefs this to define the real main()
 */
#define main app_main

#endif /* __EMSCRIPTEN__ */
#endif /* EMSCRIPTEN_SECTIONS_OVERRIDE_H */
