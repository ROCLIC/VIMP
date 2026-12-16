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
def preview(tool, folder, *, bridge=False):
    packet = json.loads(subprocess.check_output([tool, "inspect-ui", folder], timeout=8))
    prefix = "/" + secrets.token_hex(20) + "/"
    files = {prefix + name: bytes.fromhex(value) for name, value in packet["files"].items()}

    lock = threading.Lock()
    if bridge:
        files[prefix + "_vimp/windows.js"] = (Path(__file__).parent / "nui/windows.js").read_bytes()
        files[prefix + "_vimp/bridge.js"] = (Path(__file__).parent / "nui/bridge.js").read_bytes()

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_POST(self):
            if (not bridge or self.path != prefix + "_vimp/exchange"
                    or self.headers.get("Host") != address or self.headers.get("Origin") != "null"
                    or self.headers.get_content_type() != "text/plain"
                    or self.headers.get("Transfer-Encoding")):
                return self.send_error(403)
            size = self.headers.get("Content-Length", "")
            if not size.isdecimal() or len(size) > 4 or not 1 <= int(size) <= 2048:
                return self.send_error(413)
            self.connection.settimeout(3)
            data = self.rfile.read(int(size))
            if len(data) != int(size) or b"\n" in data or b"\r" in data or b"\0" in data:
                return self.send_error(400)
            with lock:
                host.stdin.write(data + b"\n")
                host.stdin.flush()
                result = host.stdout.readline(32768)
            if not result:
                return self.send_error(503)
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Access-Control-Allow-Origin", "null")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(result)))
            self.end_headers()
            self.wfile.write(result)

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
                             + (f"connect-src http://{address}; " if bridge else "") +
                             "base-uri 'none'; frame-ancestors 'none'; form-action 'none'")
            self.end_headers()
            self.wfile.write(payload)

    # ROCLIC
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        address = f"127.0.0.1:{server.server_port}"
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        if bridge:
            host = subprocess.Popen([tool, "nui-host", folder], stdin=subprocess.PIPE,
                                    stdout=subprocess.PIPE)
            try:
                if json.loads(host.stdout.readline(512)) != {"ready": Path(folder).name}:
                    raise RuntimeError("Unexpected interface owner")
            except Exception:
                host.kill()
                host.wait()
                raise
        worker.start()
        try:
            yield "http://" + address + prefix + packet["page"]
        finally:
            server.shutdown()
            worker.join()
            if bridge:
                host.stdin.close()
                try:
                    host.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    host.kill()
                    host.wait()
                host.stdout.close()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--bridge", action="store_true")
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    with preview(args.tool.resolve(), args.folder, bridge=args.bridge) as url:
        print(url, flush=True)
        try:
            threading.Event().wait()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
# ROCLIC
