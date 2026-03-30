/*
 * Minimal Memfault shell commands for WASM.
 * Replaces the full demo CLI which uses computed gotos (unsupported in WASM).
 */
#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include <stdio.h>
#include <string.h>

#include "memfault/components.h"
#include "memfault/http/http_client.h"
#include "memfault/util/base64.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

/* Post pending chunks to the Memfault backend via fetch proxy */
static int cmd_mflt_post_chunks(const struct shell *sh, size_t argc,
                                 char **argv)
{
    shell_print(sh, "Posting Memfault data...");
    /* Call post_chunk multiple times to drain pending messages.
     * Each call sends one chunk and advances the packetizer. */
    for (int i = 0; i < 10; i++) {
        int rc = memfault_http_client_post_chunk();
        if (rc != 0) {
            break;  /* No more data */
        }
        shell_print(sh, "  chunk %d sent", i + 1);
    }
    return 0;
}

/* Trigger a heartbeat collection */
static int cmd_mflt_heartbeat(const struct shell *sh, size_t argc,
                               char **argv)
{
    shell_print(sh, "Triggering heartbeat...");
    memfault_metrics_heartbeat_debug_trigger();
    return 0;
}

/* Override the SDK's weak chunk export output function.
 * Route directly to printf (→ browser console) and accumulate for clipboard. */
static char s_export_clipboard[16384];
static size_t s_export_clip_pos;
static int s_export_count;

void memfault_data_export_base64_encoded_chunk(const char *base64_chunk)
{
    /* Print to stdout → browser console */
    printf("%s\n", base64_chunk);

    /* Accumulate for clipboard */
    size_t len = strlen(base64_chunk);
    if (s_export_clip_pos + len + 2 < sizeof(s_export_clipboard)) {
        memcpy(s_export_clipboard + s_export_clip_pos, base64_chunk, len);
        s_export_clip_pos += len;
        s_export_clipboard[s_export_clip_pos++] = '\n';
    }
    s_export_count++;
}

/* Export chunks using the SDK's official export API. */
static int cmd_mflt_export(const struct shell *sh, size_t argc,
                            char **argv)
{
    s_export_clip_pos = 0;
    s_export_count = 0;

    shell_print(sh, "Exporting chunks...");
    memfault_data_export_dump_chunks();
    s_export_clipboard[s_export_clip_pos] = '\0';

    if (s_export_count > 0) {
#ifdef __EMSCRIPTEN__
        /* Single console.log with all chunks + clipboard copy */
        EM_ASM({
            var text = UTF8ToString($0);
            console.log('=== MEMFAULT CHUNKS (' + $1 + ') ===\n' + text);
            if (navigator.clipboard && navigator.clipboard.writeText) {
                navigator.clipboard.writeText(text).then(function() {
                    console.log('Copied to clipboard');
                }).catch(function(e) {
                    console.log('Clipboard failed');
                });
            }
        }, s_export_clipboard, s_export_count);
#endif
        shell_print(sh, "Exported %d chunks (check console / clipboard)", s_export_count);
    } else {
        shell_print(sh, "No chunks to export");
    }
    return 0;
}

/* Get device info */
static int cmd_mflt_device_info(const struct shell *sh, size_t argc,
                                 char **argv)
{
    sMemfaultDeviceInfo info;
    memfault_platform_get_device_info(&info);
    shell_print(sh, "Serial:   %s", info.device_serial);
    shell_print(sh, "SW Type:  %s", info.software_type);
    shell_print(sh, "SW Ver:   %s", info.software_version);
    shell_print(sh, "HW Ver:   %s", info.hardware_version);
    return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(mflt_cmds,
    SHELL_CMD(post_chunks, NULL, "Post chunks to Memfault", cmd_mflt_post_chunks),
    SHELL_CMD(heartbeat, NULL, "Trigger heartbeat", cmd_mflt_heartbeat),
    SHELL_CMD(export, NULL, "Export chunks as base64", cmd_mflt_export),
    SHELL_CMD(device_info, NULL, "Show device info", cmd_mflt_device_info),
    SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(mflt, &mflt_cmds, "Memfault commands", NULL);
