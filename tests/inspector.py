# ROCLIC
"""Local VIMP inspection UI, scoped to disposable lab sessions."""
import argparse
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import secrets
import subprocess
import sys
from threading import Lock, Thread
import webbrowser

from transport_conditions import observe


@contextmanager
def laboratory(binary):
    state = {"sample": None, "error": None, "done": False}
    token = secrets.token_hex(24)
    lock = Lock()
    suffix = ".exe" if sys.platform == "win32" else ""
    page = Path(__file__).with_name("inspector.html").read_bytes()

    class Handler(BaseHTTPRequestHandler):
        def setup(self):
            self.request.settimeout(10)
            super().setup()

        def log_message(self, *args):
            pass

        def response(self, data, kind="application/json", status=200):
            raw = data if isinstance(data, bytes) else json.dumps(data).encode()
            self.send_response(status)
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Type", kind + "; charset=utf-8")
            self.send_header("Content-Length", str(len(raw)))
            self.send_header("X-Frame-Options", "DENY")
            self.send_header("Referrer-Policy", "no-referrer")
            self.send_header("Content-Security-Policy",
                             "default-src 'none'; connect-src 'self'; style-src 'unsafe-inline'; "
                             "script-src 'unsafe-inline'; base-uri 'none'; frame-ancestors 'none'")
            self.end_headers()
            self.wfile.write(raw)

        def allowed(self, path):
            return self.headers.get_all("Host") == [host] and self.path == "/" + token + "/" + path

        def do_GET(self):
            if self.allowed(""):
                self.response(page, "text/html")
            elif self.allowed("sample"):
                self.response(state.copy())
            else:
                self.send_error(404)

        def do_POST(self):
            if not self.allowed("measure") or self.headers.get_all("Origin") != ["http://" + host]:
                self.send_error(403)
                return
            try:
                lengths = self.headers.get_all("Content-Length", [])
                if "Transfer-Encoding" in self.headers or len(lengths) != 1 or not lengths[0].isascii() or not lengths[0].isdigit():
                    raise ValueError()
                size = int(lengths[0])
                if not 1 <= size <= 128:
                    raise ValueError()
                body = self.rfile.read(size)
                if len(body) != size:
                    raise ValueError()
                args = json.loads(body)
                lag, loss = args["lag"], args["loss"]
                if type(lag) is not int or type(loss) is not int or not 0 <= lag <= 100 or not 0 <= loss <= 10:
                    raise ValueError()
            except (ValueError, KeyError, TypeError):
                self.send_error(400)
                return
            if not lock.acquire(False):
                self.send_error(409)
                return
            try:
                report = observe(binary, lag, loss)
            except Exception as exc:
                print("VIMP:", exc, file=sys.stderr)
                self.response({"error": "No se completó el ensayo. Revisa la consola."}, status=500)
            else:
                self.response(report)
            finally:
                lock.release()

    # ROCLIC
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as http, subprocess.Popen(
            [binary / ("vimp-inspect" + suffix)], stdout=subprocess.PIPE, text=True) as process:
        host = "127.0.0.1:" + str(http.server_port)

        def read():
            try:
                for line in process.stdout:
                    state["sample"] = json.loads(line)
                if process.wait():
                    state["error"] = "Sesión interrumpida. Revisa la consola."
            except ValueError:
                state["error"] = "Muestra inválida."
            finally:
                state["done"] = True

        reader = Thread(target=read, daemon=True)
        reader.start()
        thread = Thread(target=http.serve_forever, daemon=True)
        thread.start()
        try:
            yield "http://" + host + "/" + token + "/"
        finally:
            http.shutdown()
            thread.join()
            if process.poll() is None:
                process.terminate()
            reader.join(timeout=3)
            with lock:
                pass


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    args = parser.parse_args()
    with laboratory(args.binary.resolve()) as url:
        print(url, flush=True)
        webbrowser.open(url)
        try:
            input("Pulsa Intro para cerrar el laboratorio. ")
        except (KeyboardInterrupt, EOFError):
            pass
# ROCLIC
