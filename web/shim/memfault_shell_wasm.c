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

/* Export chunks as base64 and copy to clipboard */
static int cmd_mflt_export(const struct shell *sh, size_t argc,
                            char **argv)
{
    uint8_t buf[512];
    char b64[700]; /* ~4/3 * 512 */
    size_t buf_len;
    int chunks = 0;

    /* Collect all chunks as base64, separated by newlines */
    static char clipboard_buf[8192];
    size_t clip_pos = 0;

    while (1) {
        buf_len = sizeof(buf);
        bool more = memfault_packetizer_get_chunk(buf, &buf_len);
        if (!more && buf_len == 0) {
            break;
        }

        /* Base64 encode */
        memfault_base64_encode(buf, buf_len, b64);
        size_t b64_len = strlen(b64);

        /* Build MC: line for Memfault chunks debug format */
        shell_print(sh, "MC:%s", b64);

        /* Accumulate for clipboard */
        if (clip_pos + b64_len + 5 < sizeof(clipboard_buf)) {
            memcpy(clipboard_buf + clip_pos, "MC:", 3);
            clip_pos += 3;
            memcpy(clipboard_buf + clip_pos, b64, b64_len);
            clip_pos += b64_len;
            clipboard_buf[clip_pos++] = '\n';
        }

        chunks++;
        if (!more) break;
    }

    clipboard_buf[clip_pos] = '\0';

    if (chunks > 0) {
#ifdef __EMSCRIPTEN__
        /* Copy to browser clipboard */
        EM_ASM({
            var text = UTF8ToString($0);
            if (navigator.clipboard && navigator.clipboard.writeText) {
                navigator.clipboard.writeText(text).then(function() {
                    console.log('Memfault chunks copied to clipboard (' + $1 + ' chunks)');
                }).catch(function(err) {
                    console.log('Clipboard write failed: ' + err);
                });
            }
        }, clipboard_buf, chunks);
#endif
        shell_print(sh, "Exported %d chunks (copied to clipboard)", chunks);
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
