#!/usr/bin/env python3
"""
HTTP server with COOP/COEP headers and Memfault chunk proxy.
Usage: python3 serve.py [port] [directory]

Set MEMFAULT_PROJECT_KEY env var for chunk proxying.
"""
import http.server
import sys
import os
import urllib.request
import urllib.error

MEMFAULT_CHUNKS_URL = "https://chunks.memfault.com/api/v0/chunks"
MEMFAULT_PROJECT_KEY = os.environ.get("MEMFAULT_PROJECT_KEY", "")


class WASMHandler(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0")
        super().end_headers()

    def do_POST(self):
        """Handle POST requests — proxy Memfault chunk uploads."""
        if self.path.startswith("/api/proxy/chunks/"):
            self._proxy_memfault_chunks()
        else:
            self.send_error(404, "Not found")

    def _proxy_memfault_chunks(self):
        """Forward chunk data to Memfault backend."""
        device_serial = self.path.split("/api/proxy/chunks/")[-1]
        content_length = int(self.headers.get("Content-Length", 0))
        body = self.rfile.read(content_length) if content_length > 0 else b""

        if not MEMFAULT_PROJECT_KEY:
            print(f"[proxy] No MEMFAULT_PROJECT_KEY set — "
                  f"chunk from {device_serial} ({len(body)} bytes) dropped")
            self.send_response(202)
            self.send_header("Content-Type", "text/plain")
            self.end_headers()
            self.wfile.write(b"Accepted (no project key configured)")
            return

        print(f"[proxy] {device_serial}: {len(body)} bytes, "
              f"first 8: {body[:8].hex() if body else 'empty'}")
        upstream_url = f"{MEMFAULT_CHUNKS_URL}/{device_serial}"
        req = urllib.request.Request(
            upstream_url,
            data=body,
            headers={
                "Content-Type": "application/octet-stream",
                "Memfault-Project-Key": MEMFAULT_PROJECT_KEY,
            },
            method="POST",
        )

        try:
            with urllib.request.urlopen(req) as resp:
                status = resp.status
                resp_body = resp.read()
            print(f"[proxy] {device_serial}: {len(body)} bytes → "
                  f"Memfault ({status})")
            self.send_response(status)
            self.send_header("Content-Type", "text/plain")
            self.end_headers()
            self.wfile.write(resp_body)
        except urllib.error.HTTPError as e:
            print(f"[proxy] {device_serial}: Memfault error {e.code}: "
                  f"{e.read().decode()}")
            self.send_response(e.code)
            self.send_header("Content-Type", "text/plain")
            self.end_headers()
            self.wfile.write(b"Proxy error")
        except Exception as e:
            print(f"[proxy] {device_serial}: Error: {e}")
            self.send_response(502)
            self.send_header("Content-Type", "text/plain")
            self.end_headers()
            self.wfile.write(b"Bad gateway")


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    directory = sys.argv[2] if len(sys.argv) > 2 else "."

    os.chdir(directory)
    server = http.server.HTTPServer(("", port), WASMHandler)
    print(f"Serving {os.path.abspath('.')} at http://localhost:{port}")
    print("(with COOP/COEP headers for SharedArrayBuffer)")
    if MEMFAULT_PROJECT_KEY:
        print(f"Memfault proxy enabled (key: {MEMFAULT_PROJECT_KEY[:8]}...)")
    else:
        print("Memfault proxy: no MEMFAULT_PROJECT_KEY set (chunks will be dropped)")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down.")
        server.shutdown()


if __name__ == "__main__":
    main()
