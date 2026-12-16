# ROCLIC
"""Compare local WinForms hosts under identical DOM updates, with no game running."""
import argparse
import hashlib
from http.server import HTTPServer, BaseHTTPRequestHandler
import json
from pathlib import Path
import secrets
import statistics
import subprocess
import time

import psutil

SCRIPT = Path(__file__).with_name("workload.js").read_bytes()
HTML = b"""<!doctype html><meta charset=utf-8><style>
body{margin:0;font:14px Arial}main{width:900px;display:grid;grid-template-columns:repeat(7,1fr)}
section{padding:6px;color:#eee;background:#14263d}div{padding:4px;border-bottom:1px solid #234}
</style><main></main><script src="workload.js"></script>"""


def sample(pid):
    root = psutil.Process(pid)
    private = 0
    for item in [root, *root.children(recursive=True)]:
        try:
            private += item.memory_info().private
        except psutil.NoSuchProcess:
            continue
    return round(private / 1048576, 2)


def run(host, engine, profile):
    profile.mkdir()
    reports = []
    prefix = "/" + secrets.token_hex(16) + "/"

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_GET(self):
            files = {prefix: ("text/html", HTML), prefix+"workload.js": ("text/javascript", SCRIPT)}
            if self.path not in files:
                return self.send_error(404)
            mime, data = files[self.path]
            self.send_response(200)
            self.send_header("Content-Type", mime + "; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Content-Security-Policy",
                             "default-src 'none'; style-src 'unsafe-inline'; script-src 'self'; connect-src 'self'")
            self.end_headers()
            self.wfile.write(data)

        def do_POST(self):
            length = int(self.headers.get("Content-Length", "0"))
            if self.path != prefix + "result" or not 1 <= length <= 4096:
                return self.send_error(400)
            reports.append((time.perf_counter(), json.loads(self.rfile.read(length))))
            self.send_response(204)
            self.end_headers()

    # ROCLIC
    with HTTPServer(("127.0.0.1", 0), Handler) as server:
        address = f"http://127.0.0.1:{server.server_port}{prefix}"
        server.timeout = 0.04
        started = time.perf_counter()
        proc = subprocess.Popen([host, engine, address, profile], cwd=host.parent,
                                creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            memory = []
            while len(reports) < 2:
                if proc.poll() is not None or time.perf_counter() - started > 35:
                    raise RuntimeError((engine, proc.returncode, reports))
                server.handle_request()
                if reports:
                    memory.append(sample(proc.pid))
            ready, first = reports[0]
            finished, last = reports[1]
            assert first["rows"] == 84 and first["width"] == 900
            assert last["checksum"] == 450000 and last["last"] == "VIMP 582"
            assert len(last["batches"]) == 20
            return dict(engine=engine, startup_ms=round(1000*(ready-started), 2),
                        elapsed_ms=round(1000*(finished-ready), 2),
                        layout_ms=round(sum(last["batches"]), 2), samples=len(memory),
                        private_mib=statistics.median(memory), peak_mib=max(memory),
                        agent=first["agent"], features=last["features"])
        finally:
            (profile / "finished").touch()
            try:
                code = proc.wait(timeout=8)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
                raise
            if code:
                raise RuntimeError((engine, code))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("cache", type=Path)
    parser.add_argument("--rounds", type=int, default=5)
    args = parser.parse_args()
    cache = args.cache.resolve()
    folder = cache / ("trial-" + secrets.token_hex(6))
    folder.mkdir()
    print(folder, flush=True)
    results = []
    for i in range(args.rounds):
        engines = ["cef", "webview"]
        for engine in (engines if i % 2 == 0 else engines[::-1]):
            row = run(cache / "bin/Host.exe", engine, folder / (engine + str(i)))
            results.append(row)
            print(row, flush=True)
    print(json.dumps(dict(workload=hashlib.sha256(HTML+SCRIPT).hexdigest(), runs=results)))


if __name__ == "__main__":
    main()
# ROCLIC
