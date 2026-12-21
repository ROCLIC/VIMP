# ROCLIC
"""Measure the Windows launcher against a fixed, isolated catalog."""
import argparse
import ctypes as c
from ctypes import wintypes as w
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import statistics
import subprocess
import tempfile
import threading
import time

from launcher_smoke import eventually, find_window, send, set_text, stop, user32


class Catalog(BaseHTTPRequestHandler):
    data = json.dumps({"servers": [
        {"id": f"s{i}", "name": f"Puerto Élite {i:03}", "host": "127.0.0.1", "port": 30000 + i,
         "players": i % 33, "capacity": 32, "online": True} for i in range(500)
    ]}).encode()

    def do_GET(self):
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(self.data)))
        self.end_headers()
        self.wfile.write(self.data)

    def log_message(self, *_):
        pass


def memory(process):
    class Counters(c.Structure):
        _fields_ = [("size", w.DWORD), ("faults", w.DWORD), ("peak", c.c_size_t),
                    ("resident", c.c_size_t), ("remaining", c.c_size_t * 6)]

    query = c.WinDLL("psapi").GetProcessMemoryInfo
    query.argtypes = [w.HANDLE, c.POINTER(Counters), w.DWORD]
    info = Counters()
    assert query(int(process._handle), c.byref(info), c.sizeof(info))
    return info.resident


def sample(executable, port):
    start = subprocess.STARTUPINFO()
    start.dwFlags = subprocess.STARTF_USESHOWWINDOW
    with tempfile.TemporaryDirectory(prefix="vimp-ui-") as folder:
        begin = time.perf_counter_ns()
        process = subprocess.Popen([executable], startupinfo=start, cwd=folder,
                                   env=dict(os.environ, LOCALAPPDATA=folder))
        try:
            window = eventually(lambda: find_window(process.pid))
            edit = eventually(lambda: user32.GetDlgItem(window, 110))
            send(edit, 0)
            ready = time.perf_counter_ns()
            combo = user32.GetDlgItem(window, 108)
            set_text(user32.GetDlgItem(window, 107), f"http://127.0.0.1:{port}")
            send(window, 0x0111, 106, user32.GetDlgItem(window, 106))
            eventually(lambda: send(combo, 0x0146) == 500)
            loaded = time.perf_counter_ns()
            # ROCLIC
            times = []
            for _ in range(10):
                for text, count in [("elite", 500), ("elite 4", 100), ("elite 42", 10),
                                    ("elite 421", 1), ("unknown", 0), ("", 500)]:
                    t = time.perf_counter_ns()
                    set_text(edit, text)
                    times.append(time.perf_counter_ns() - t)
                    assert send(combo, 0x0146) == count
            return {"ready_ms": (ready - begin) / 1e6, "catalog_ms": (loaded - ready) / 1e6,
                    "median_ms": statistics.median(times) / 1e6,
                    "p95_ms": sorted(times)[56] / 1e6, "resident_bytes": memory(process)}
        finally:
            if process.poll() is None and (hwnd := find_window(process.pid)):
                user32.PostMessageW(hwnd, 0x0010, 0, 0)
                process.wait(timeout=5)
            stop(process)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("executables", type=Path, nargs="+")
    args = parser.parse_args()
    with ThreadingHTTPServer(("127.0.0.1", 0), Catalog) as directory:
        threading.Thread(target=directory.serve_forever, daemon=True).start()
        try:
            runs = [[sample(exe.resolve(), directory.server_port) for exe in args.executables]
                    for _ in range(5)]
            print(json.dumps(runs, indent=2))
        finally:
            directory.shutdown()


if __name__ == "__main__":
    main()
# ROCLIC
