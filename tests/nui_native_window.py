# ROCLIC
"""Exercise the installed WebView2 runtime against the SDK, Lua and a private client."""
import argparse
from contextlib import ExitStack
from ctypes import byref, create_unicode_buffer, wintypes
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
import os
from pathlib import Path
import secrets
import socket
import subprocess
import sys
import tempfile
import threading
from unittest.mock import patch
from urllib.parse import urlsplit

from launcher_smoke import enum_callback, eventually, stop, user32

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "sdk"), str(ROOT / "services")]
from game_invite import issue, read_key
from launcher_roleplay import check_launcher
from nui.build_window import build
from nui_preview import native_window, preview, run_window


def close_window(process):
    found = None
    user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, wintypes.INT]

    @enum_callback
    def inspect(window, _):
        nonlocal found
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(window, byref(owner))
        if owner.value == process.pid:
            title = create_unicode_buffer(80)
            user32.GetWindowTextW(window, title, len(title))
            if title.value == "VIMP":
                found = window
                return False
        return True

    user32.EnumWindows(inspect, 0)
    assert found and user32.PostMessageW(found, 0x0010, 0, 0)
    assert process.wait(timeout=8) == 0


def check_bridge(tool, root, window):
    visited = threading.Event()

    class OtherOrigin(BaseHTTPRequestHandler):
        def do_GET(self):
            visited.set()
            self.send_response(204)
            self.end_headers()

        def log_message(self, *args):
            pass

    with ExitStack() as stack:
        listener = stack.enter_context(HTTPServer(("127.0.0.1", 0), OtherOrigin))
        worker = threading.Thread(target=listener.serve_forever, daemon=True)
        worker.start()
        stack.callback(worker.join, 2)
        stack.callback(listener.shutdown)
        folder = root / "probe"
        folder.mkdir()
        manifest = dict(name="probe", clientScript="main.lua", uiPage="ui/index.html",
                        files=["ui/index.html", "ui/app.js"], uiTopics=["echo", "confirmed"])
        (folder / "resource.json").write_text(json.dumps(manifest))
        (folder / "ui").mkdir()
        (folder / "main.lua").write_text("""
            nui.listen("echo")
            nui.listen("confirmed")
            local count = 0
            function on_nui_message(owner, topic, value)
                if topic == "echo" then count = count + 1 return count end
                if count == 2 and value == "local" then nui.send("passed", true) end
                return true
            end
        """)
        (folder / "ui/index.html").write_text(
            '<!doctype html><body>VIMP<script src="../_vimp/bridge.js"></script>'
            '<script src="app.js"></script></body>')
        (folder / "ui/app.js").write_text("""
            (async () => {
                const reply = await vimp.request("echo", true)
                if (reply.value === 1) return location.reload()
                if (reply.value !== 2 || reply.id !== 2) return
                const other = "http://127.0.0.1:PORT/outside"
                window.open(other)
                setTimeout(() => vimp.request("confirmed", "local"), 350)
                location.assign(other)
            })()
        """.replace("PORT", str(listener.server_port)))
        trace = []
        with preview(tool, folder, bridge=True, trace=trace.append, supervised=True) as (url, host):
            with native_window(window, url, hidden=True) as process:
                eventually(lambda: len(trace) >= 3 or process.poll() is not None, timeout=24)
                assert process.poll() is None, (process.returncode, trace)
                assert [r["id"] for r in trace] == [1, 2, 3] and trace[-1]["messages"] == 1
                assert not visited.is_set() and url not in str(process.args)
                assert not (window.parent / "profile").exists()
            assert process.returncode == 0 and not visited.is_set()
        assert host.returncode == 0
        with socket.socket() as connection:
            assert connection.connect_ex(("127.0.0.1", urlsplit(url).port)) != 0

        # A retired Lua owner must not leave an unattended window behind.
        retired = threading.Event()

        def retire(event):
            if event["id"] == 3:
                host.stdin.close()
                retired.set()

        with preview(tool, folder, bridge=True, supervised=True, trace=retire) as (url, host):
            try:
                run_window(window, url, host, hidden=True)
            except RuntimeError as exc:
                assert "owner exited" in str(exc) and retired.is_set() and host.returncode == 0
            else:
                raise AssertionError("Owner exit was ignored")


# ROCLIC
def check_connected(bins, root, window, package):
    example = ROOT / "examples/roleplay"
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    config = json.loads((example / "server.json").read_text())
    config["port"] = port
    path = root / "config.json"
    path.write_text(json.dumps(config))
    key, status, log = root / "join.key", root / "status.json", root / "server.log"
    key.write_text(secrets.token_hex(32), encoding="ascii")
    lease = root / "server.lease"
    lease.touch()
    done = threading.Event()

    def maintain_server():
        while not done.wait(3):
            lease.touch()

    heartbeat = threading.Thread(target=maintain_server, daemon=True)
    with log.open("wb") as output:
        server = subprocess.Popen([bins / "vimp-server.exe", "--config", path, "--world", "empty",
                                   "--resources", example / "resources", "--resource-db", root / "rp.sqlite",
                                   "--status-file", status, "--join-key", key, "--supervisor-lease", lease],
                                  stdout=output, stderr=subprocess.STDOUT, cwd=root)
    heartbeat.start()
    try:
        eventually(lambda: status.exists() or server.poll() is not None)
        assert server.poll() is None
        ticket = issue(read_key(key), status, "visitor", 30, account_id=20)
        trace = []
        with preview(bins / "vimp-resource.exe", example / "client/rp", bridge=True,
                     live=(bins / "vimp-client.exe", port, "visitor"), ticket=ticket,
                     trace=trace.append, supervised=True) as (url, host):
            with native_window(window, url, hidden=True) as process:
                eventually(lambda: any(r["messages"] for r in trace) or process.poll() is not None, timeout=24)
                assert process.poll() is None and all(r["status"] == "ok" for r in trace), trace
                assert ticket not in str(process.args) + str(trace) + url
                close_window(process)
        assert host.returncode == 0
        eventually(lambda: "Client requested disconnect" in log.read_text())
        assert "verified for visitor" in log.read_text() and ticket not in log.read_text()
        check_launcher(root, bins, package, port, status, key, log)
    finally:
        done.set()
        heartbeat.join()
        try:
            lease.unlink()
            assert server.wait(timeout=5) == 0
        finally:
            stop(server)


def main():
    if not __debug__:
        raise RuntimeError("Assertions required")
    parser = argparse.ArgumentParser()
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--bin-dir", type=Path, required=True)
    args = parser.parse_args()
    bins = args.bin_dir.resolve()
    with tempfile.TemporaryDirectory(prefix="vimp-native-test-") as folder:
        root = Path(folder)
        try:
            build(Path(__file__), root / "bad")
        except ValueError:
            assert not (root / "bad").exists()
        else:
            raise AssertionError("Accepted a mismatched SDK")
        window = build(args.package.resolve(), root / "window")
        for url in ("http://127.0.0.2:80/index.html", "http://127.0.0.1:8080/index.html",
                    "file:///C:/invalid.html", "x" * 513):
            result = subprocess.run([window], input=url.encode() + b"\n", timeout=5,
                                    cwd=root, creationflags=subprocess.CREATE_NO_WINDOW)
            assert result.returncode == 2
        with patch.object(tempfile, "tempdir", str(root)):
            with patch.dict(os.environ, VIMP_JOIN_TICKET="unused", WEBVIEW2_USER_DATA_FOLDER=str(root / "foreign")):
                check_bridge(bins / "vimp-resource.exe", root, window)
                check_connected(bins, root, window, args.package.resolve())
        assert not (root / "foreign").exists() and not list(root.glob("vimp-webview-*"))
    print("Native WebView2 verified Lua, reload, navigation confinement, closure, private UDP and launcher lifecycle")


if __name__ == "__main__":
    main()
# ROCLIC
