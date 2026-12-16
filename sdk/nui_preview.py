# ROCLIC
"""Serve an inspected VIMP interface from memory on an ephemeral loopback origin."""
import argparse
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import secrets
import subprocess
import threading

MIME = {".html": "text/html; charset=utf-8", ".css": "text/css", ".js": "text/javascript",
        ".txt": "text/plain", ".json": "application/json", ".png": "image/png", ".woff2": "font/woff2"}


@contextmanager
def preview(tool, folder):
    packet = json.loads(subprocess.check_output([tool, "inspect-ui", folder], timeout=8))
    prefix = "/" + secrets.token_hex(20) + "/"
    files = {prefix + name: bytes.fromhex(value) for name, value in packet["files"].items()}

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_GET(self):
            if self.headers.get("Host") != address or self.path not in files:
                self.send_response(404)
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            payload = files[self.path]
            self.send_response(200)
            self.send_header("Content-Type", MIME[Path(self.path).suffix])
            self.send_header("Content-Length", str(len(payload)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Referrer-Policy", "no-referrer")
            self.send_header("Content-Security-Policy",
                             "sandbox allow-scripts; default-src 'none'; script-src 'self'; "
                             "style-src 'self'; img-src 'self'; font-src 'self'; "
                             "base-uri 'none'; frame-ancestors 'none'; form-action 'none'")
            self.end_headers()
            self.wfile.write(payload)

    # ROCLIC
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        address = f"127.0.0.1:{server.server_port}"
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        try:
            yield "http://" + address + prefix + packet["page"]
        finally:
            server.shutdown()
            worker.join()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    with preview(args.tool.resolve(), args.folder) as url:
        print(url, flush=True)
        try:
            threading.Event().wait()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
# ROCLIC
