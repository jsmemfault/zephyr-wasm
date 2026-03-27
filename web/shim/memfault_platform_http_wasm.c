/*
 * Memfault HTTP transport for Emscripten/WASM.
 *
 * Instead of TCP/TLS sockets, we use JavaScript fetch() via EM_ASM
 * to POST chunks to a same-origin proxy, which forwards to Memfault.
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

/* Static HTTP client instance */
static struct {
    bool active;
} s_http_client;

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
    /* fetch() is async but we fire-and-forget for simplicity */
    return 0;
}

int memfault_platform_http_response_get_status(
    const sMfltHttpResponse *response, uint32_t *status_out)
{
    *status_out = 202; /* Accepted */
    return 0;
}

/*
 * Post all pending chunks to the Memfault backend via the JS fetch proxy.
 * Each chunk is POSTed to /api/proxy/chunks/<device_serial>.
 */
int memfault_platform_http_client_post_data(sMfltHttpClient *client,
    MemfaultHttpClientResponseCallback callback, void *ctx)
{
    uint8_t buf[1024];
    size_t buf_len;
    int chunks_sent = 0;

    /* Get device serial for the URL */
    sMemfaultDeviceInfo info;
    memfault_platform_get_device_info(&info);

    while (1) {
        buf_len = sizeof(buf);
        bool more = memfault_packetizer_get_chunk(buf, &buf_len);
        if (!more && buf_len == 0) {
            break;
        }

#ifdef __EMSCRIPTEN__
        /* POST chunk to same-origin proxy via JavaScript fetch() */
        EM_ASM({
            var serial = UTF8ToString($2);
            var data = HEAPU8.slice($0, $0 + $1);
            fetch('/api/proxy/chunks/' + serial, {
                method: 'POST',
                headers: {'Content-Type': 'application/octet-stream'},
                body: data
            }).then(function(resp) {
                if (!resp.ok) {
                    console.error('Memfault chunk POST failed: ' + resp.status);
                }
            }).catch(function(err) {
                console.error('Memfault chunk POST error: ' + err);
            });
        }, buf, buf_len, info.device_serial);
#endif

        chunks_sent++;
        printf("[memfault] Sent chunk %d (%zu bytes)\n", chunks_sent, buf_len);

        if (!more) {
            break;
        }
    }

    if (chunks_sent > 0) {
        printf("[memfault] Total chunks sent: %d\n", chunks_sent);
    }

    return 0;
}
