#!/usr/bin/env python3
"""
HTTP server with COOP/COEP headers required for SharedArrayBuffer.
Usage: python3 serve.py [port] [directory]
"""
import http.server
import sys
import os


class COOPCOEPHandler(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cache-Control", "no-cache")
        super().end_headers()


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    directory = sys.argv[2] if len(sys.argv) > 2 else "."

    os.chdir(directory)
    server = http.server.HTTPServer(("", port), COOPCOEPHandler)
    print(f"Serving {os.path.abspath('.')} at http://localhost:{port}")
    print("(with COOP/COEP headers for SharedArrayBuffer)")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down.")
        server.shutdown()


if __name__ == "__main__":
    main()
