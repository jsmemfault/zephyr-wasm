/*
 * Memfault HTTP transport for Emscripten/WASM.
 *
 * Uses the multi-packet packetizer API directly to properly sequence
 * chunks, then POSTs each via async fetch from the worker thread.
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "memfault/core/data_packetizer.h"
#include "memfault/core/platform/device_info.h"
#include "memfault/http/platform/http_client.h"

static struct { bool active; } s_http_client;

sMfltHttpClient *memfault_platform_http_client_create(void)
{
    s_http_client.active = true;
    return (sMfltHttpClient *)&s_http_client;
}

int memfault_platform_http_client_destroy(sMfltHttpClient *client)
{
    s_http_client.active = false;
    return 0;
}

int memfault_platform_http_client_wait_until_requests_completed(
    sMfltHttpClient *client, uint32_t timeout_ms)
{
    return 0;
}

int memfault_platform_http_response_get_status(
    const sMfltHttpResponse *response, uint32_t *status_out)
{
    *status_out = 202;
    return 0;
}

static void post_chunk_data(const uint8_t *data, int len, const char *serial)
{
#ifdef __EMSCRIPTEN__
    EM_ASM({
        var d = new Uint8Array($1);
        d.set(HEAPU8.subarray($0, $0 + $1));
        fetch('/api/proxy/chunks/' + UTF8ToString($2), {
            method: 'POST',
            headers: {'Content-Type': 'application/octet-stream'},
            body: d
        }).then(function(r) {
            console.log('Memfault POST: ' + r.status + ' (' + $1 + 'B)');
        });
    }, data, len, serial);
#endif
}

int memfault_platform_http_client_post_data(sMfltHttpClient *client,
    MemfaultHttpClientResponseCallback callback, void *ctx)
{
    uint8_t buf[256];
    int total_chunks = 0;

    sMemfaultDeviceInfo info;
    memfault_platform_get_device_info(&info);

    const sPacketizerConfig cfg = {
        .enable_multi_packet_chunk = true,
    };
    sPacketizerMetadata metadata;

    /* Outer loop: iterate over messages (heartbeat, reboot, etc.) */
    int max_messages = 10;
    int msg_count = 0;

    while (msg_count < max_messages && memfault_packetizer_begin(&cfg, &metadata)) {
        msg_count++;
        printf("[memfault] Message %d: %d bytes total, single_chunk=%d\n",
               msg_count, (int)metadata.single_chunk_message_length,
               metadata.single_chunk_message_length > 0 ? 1 : 0);

        /* Inner loop: get all chunks for this message */
        eMemfaultPacketizerStatus status;
        do {
            size_t buf_len = sizeof(buf);
            status = memfault_packetizer_get_next(buf, &buf_len);
            if (buf_len == 0) break;

            total_chunks++;
            printf("[memfault]   chunk %d: %d bytes (status=%d)\n",
                   total_chunks, (int)buf_len, (int)status);

            post_chunk_data(buf, (int)buf_len, info.device_serial);

        } while (status == kMemfaultPacketizerStatus_MoreDataForChunk);
    }

    printf("[memfault] Done: %d messages, %d chunks\n", msg_count, total_chunks);
    return 0;
}
