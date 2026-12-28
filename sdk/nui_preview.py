# ROCLIC
"""Serve an inspected VIMP interface from memory on an ephemeral loopback origin."""
import argparse
from contextlib import contextmanager, suppress
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import hashlib
from html.parser import HTMLParser
import tempfile
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import threading
import time

MIME = {".html": "text/html; charset=utf-8", ".css": "text/css", ".js": "text/javascript",
        ".txt": "text/plain", ".json": "application/json", ".png": "image/png", ".woff2": "font/woff2"}


def _tool_environment():
    environment = dict(os.environ)
    environment.pop("VIMP_JOIN_TICKET", None)
    return environment


def _inspect(tool, folder):
    return json.loads(subprocess.check_output([tool, "inspect-ui", folder], timeout=8, env=_tool_environment()))


class LauncherClosed(Exception):
    """The launcher cancelled the request before client startup."""


@contextmanager
def preview(tool, folder, *, bridge=False, trace=None, live=None, ticket=None, supervised=False,
            launcher_rtt=None, connected=None):
    if live is not None and not bridge:
        raise ValueError("A connected client needs the explicit bridge option")
    if ticket and not live:
        raise ValueError("Invitations require a connected client")
    packet = _inspect(tool, folder)
    prefix = "/" + secrets.token_hex(20) + "/"
    files = {prefix + name: bytes.fromhex(value) for name, value in packet["files"].items()}

    lock = threading.Lock()
    lifecycle = threading.Lock()
    retired = False
    next_reply = 1
    if bridge:
        files[prefix + "_vimp/windows.js"] = (Path(__file__).parent / "nui/windows.js").read_bytes()
        files[prefix + "_vimp/bridge.js"] = (Path(__file__).parent / "nui/bridge.js").read_bytes()

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_POST(self):
            nonlocal next_reply
            if len(self.headers.get_all("Content-Length", [])) != 1 or "Transfer-Encoding" in self.headers:
                return self.send_error(403)
            allowed = (bridge and self.path == prefix + "_vimp/exchange"
                       and self.headers.get_all("Host") == [address]
                       and self.headers.get_all("Origin") == ["null"]
                       and self.headers.get_content_type() == "text/plain")
            size = self.headers["Content-Length"]
            if not size.isdecimal() or len(size) > 4 or not 1 <= int(size) <= 2048:
                return self.send_error(413 if allowed else 403)
            # Finish a bounded POST before refusing it. Closing with unread bytes
            # can reset the connection on Windows and discard the HTTP status.
            remaining = int(size)
            deadline = time.monotonic() + 3
            data = bytearray()
            while remaining:
                budget = deadline - time.monotonic()
                if budget <= 0:
                    return self.send_error(408 if allowed else 403)
                self.connection.settimeout(budget)
                try:
                    chunk = self.rfile.read1(remaining)
                except TimeoutError:
                    return self.send_error(408 if allowed else 403)
                if not chunk:
                    return self.send_error(400 if allowed else 403)
                remaining -= len(chunk)
                if allowed:
                    data.extend(chunk)
            if not allowed:
                return self.send_error(403)
            if b"\n" in data or b"\r" in data or b"\0" in data:
                return self.send_error(400)
            with lock:
                # An accepted request can finish reading after a reload. Never
                # dispatch it to a retired host or reuse the replacement session.
                try:
                    with lifecycle:
                        if retired:
                            return self.send_error(410)
                        host.stdin.write(data + b"\n")
                        host.stdin.flush()
                    result = host.stdout.readline(32768)
                    if result:
                        reply = json.loads(result)
                        if reply.get("id") == next_reply:
                            next_reply += 1
                except (OSError, ValueError):
                    return self.send_error(503)
            if not result:
                return self.send_error(503)
            if trace:
                trace({"resource": Path(folder).name, "id": reply.get("id"),
                       "status": reply.get("error", "ok"),
                       "messages": len(reply.get("messages", []))})
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Access-Control-Allow-Origin", "null")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(result)))
            self.end_headers()
            self.wfile.write(result)

        def do_GET(self):
            if (self.headers.get_all("Host") != [address] or self.path not in files or
                    (self.headers.get("Sec-Fetch-Dest") in ("document", "iframe", "frame")
                     and self.path != prefix + packet["page"])):
                self.send_response(404)
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            payload = files[self.path]
            if bridge and self.path == prefix + "_vimp/bridge.js":
                # Reloading the document keeps the same client and its sequence.
                with lock:
                    payload = payload.replace(b"__VIMP_SEQUENCE__", str(next_reply).encode("ascii"))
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
        if bridge:
            key = prefix + "_vimp/bridge.js"
            page = "http://" + address + prefix + packet["page"]
            files[key] = files[key].replace(b"__VIMP_PAGE__", page.encode("ascii"))
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        if bridge:
            environment = _tool_environment()
            command = [tool, "nui-host", folder]
            if live:
                client, port, name = live
                if type(port) is not int or not 1 <= port <= 65535:
                    raise ValueError("Expected a local server port")
                command = [client, "--host", "127.0.0.1", "--port", str(port), "--name", name,
                           "--resources", Path(folder).resolve().parent, "--ui-stdio", Path(folder).name]
                if launcher_rtt:
                    command.extend(["--launcher-rtt", launcher_rtt])
                if ticket:
                    environment["VIMP_JOIN_TICKET"] = ticket
            if connected and not connected():
                raise LauncherClosed()
            host = subprocess.Popen(command, env=environment, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
            watchdog = threading.Timer(12, host.kill)
            watchdog.daemon = True
            watchdog.start()
            try:
                greeting = host.stdout.readline(512)
                if not greeting:
                    raise ValueError("Missing interface greeting, check resource startup and connection")
                if json.loads(greeting) != {"ready": Path(folder).name}:
                    raise RuntimeError("Unexpected interface owner")
            except Exception:
                host.kill()
                host.wait()
                host.stdin.close()
                host.stdout.close()
                raise
            finally:
                watchdog.cancel()
        worker.start()
        try:
            url = "http://" + address + prefix + packet["page"]
            yield (url, host if bridge else None) if supervised else url
        finally:
            with lifecycle:
                retired = True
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


@contextmanager
def native_window(executable, url, *, hidden=False):
    """Own one native UI process, its lifetime pipe and its temporary WebView2 profile."""
    if sys.platform != "win32":
        raise ValueError("The native WebView2 window requires Windows x64")
    command = [executable.resolve(strict=True)]
    if hidden:
        command.append("--hidden")
    allowed = {"APPDATA", "LOCALAPPDATA", "PATH", "SYSTEMROOT", "WINDIR", "TEMP", "TMP",
               "PROGRAMFILES", "PROGRAMFILES(X86)", "PROGRAMW6432", "USERPROFILE",
               "ALLUSERSPROFILE", "PROGRAMDATA", "USERNAME", "USERDOMAIN", "COMSPEC",
               "SYSTEMDRIVE", "PROCESSOR_ARCHITECTURE", "NUMBER_OF_PROCESSORS"}
    environment = {key: value for key, value in os.environ.items() if key.upper() in allowed}
    folder = tempfile.TemporaryDirectory(prefix="vimp-webview-")
    try:
        process = subprocess.Popen(command, cwd=folder.name, env=environment, stdin=subprocess.PIPE,
                                   stdout=subprocess.DEVNULL, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            process.stdin.write(url.encode("ascii") + b"\n")
            process.stdin.flush()
            yield process
        finally:
            try:
                process.stdin.close()
            except BrokenPipeError:
                pass
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
                raise RuntimeError("Native VIMP window did not close")
    finally:
        # The browser process can briefly retain file locks after the controller exits.
        deadline = time.monotonic() + 8
        while True:
            try:
                folder.cleanup()
                break
            except OSError:
                if time.monotonic() >= deadline:
                    raise
                time.sleep(0.1)


def launcher_connection(metrics):
    import ctypes
    import msvcrt

    if not re.fullmatch(r"[0-9]{1,10}-[0-9]{1,10}", metrics):
        raise ValueError("Invalid launcher metrics")
    handle = ctypes.c_void_p(msvcrt.get_osfhandle(sys.stdin.fileno()))
    peek = ctypes.WinDLL("kernel32").PeekNamedPipe

    def connected():
        return bool(peek(handle, None, 0, None, None, None))

    if not connected():
        raise ValueError("Launcher pipe required")
    return connected


def launcher_handoff(metrics):
    connected = launcher_connection(metrics)
    ticket = sys.stdin.buffer.readline(114)
    account = sys.stdin.buffer.readline(34)
    if not re.fullmatch(rb"[0-9a-f]{112}\n", ticket) or not re.fullmatch(rb"[ -~]{1,32}\n", account):
        raise ValueError("Invalid launcher handoff")
    return ticket[:-1].decode("ascii"), account[:-1].decode("ascii"), connected


def run_window(executable, url, host, *, hidden=False, connected=None):
    if connected and not connected():
        return
    with native_window(executable, url, hidden=hidden) as window:
        while window.poll() is None:
            if connected and not connected():
                return
            if host is not None and host.poll() is not None:
                raise RuntimeError("The VIMP interface owner exited")
            try:
                window.wait(timeout=0.2)
            except subprocess.TimeoutExpired:
                pass
        if window.returncode:
            raise RuntimeError(f"Native VIMP window failed ({window.returncode})")


class PreviewSession:
    """Stage a new host and URL before retiring the old session."""

    def __init__(self, tool, folder, *, bridge=True, trace=None):
        self.tool = tool
        self.folder = folder
        self.bridge = bridge
        self.trace = trace
        self.active = None
        self.url = None

    def reload(self):
        candidate = preview(self.tool, self.folder, bridge=self.bridge, trace=self.trace)
        new_url = candidate.__enter__()
        old, self.active = self.active, candidate
        self.url = new_url
        if old:
            old.__exit__(None, None, None)
        return new_url

    def __enter__(self):
        self.reload()
        return self

    def __exit__(self, *exc):
        if self.active:
            self.active.__exit__(*exc)
            self.active = None
            self.url = None

def inspect_bundle(tool, folder):
    packet = _inspect(tool, folder)
    files = {}
    for name, value in packet["files"].items():
        data = bytes.fromhex(value)
        files[name] = {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}
    return {"name": folder.name, "page": packet["page"], "files": files}


class TestReport(HTMLParser):
    passed = False

    def handle_starttag(self, tag, attrs):
        if tag == "body":
            self.passed = dict(attrs).get("data-result") == "passed"


def test_page(browser, url):
    with tempfile.TemporaryDirectory(prefix="vimp-browser-") as profile:
        process = subprocess.run([browser, "--headless", "--no-first-run",
                                  "--disable-background-networking", "--user-data-dir=" + profile,
                                  "--virtual-time-budget=3000", "--dump-dom", url],
                                 capture_output=True, timeout=25, check=True, env=_tool_environment())
        report = TestReport()
        report.feed(process.stdout.decode("utf8", errors="replace"))
        if not report.passed:
            raise RuntimeError("NUI self-test did not report success")
        print("VIMP NUI self-test passed", flush=True)

def log_trace(event):
    print(json.dumps(event, sort_keys=True), file=sys.stderr, flush=True)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--inspect", action="store_true")
    parser.add_argument("--test", type=Path, metavar="BROWSER")
    parser.add_argument("--trace", action="store_true")
    parser.add_argument("--bridge", action="store_true")
    parser.add_argument("--client", type=Path, help="Connect the interface to a local VIMP client")
    parser.add_argument("--port", type=int, default=30120)
    parser.add_argument("--name", default="Player")
    parser.add_argument("--launcher-rtt", help=argparse.SUPPRESS)
    parser.add_argument("--window", type=Path, help="Run a trusted local vimp-window.exe instead of a browser tab")
    parser.add_argument("--open", action="store_true", help="Open the local page in the default browser")
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    if args.window and (args.test or args.inspect or args.open or sys.platform != "win32"):
        parser.error("--window requires Windows and cannot be used with --open, --inspect or --test")
    if args.window and not args.window.is_file():
        parser.error("Expected a compiled vimp-window.exe")
    if args.client and (not args.bridge or args.inspect):
        parser.error("--client requires --bridge and a running interface")
    invitation = os.environ.pop("VIMP_JOIN_TICKET", None)
    connected = None
    if args.launcher_rtt is not None:
        if not (args.window and args.client) or invitation or args.trace:
            parser.error("Launcher mode requires a private window and a pipe")
        invitation, args.name, connected = launcher_handoff(args.launcher_rtt)
    ticket = invitation if args.client else None
    live = (args.client.resolve(), args.port, args.name) if args.client else None
    if args.inspect:
        print(json.dumps(inspect_bundle(args.tool.resolve(), args.folder), sort_keys=True))
        return
    with suppress(LauncherClosed), preview(
        args.tool.resolve(), args.folder, bridge=args.bridge, live=live, ticket=ticket,
        trace=log_trace if args.trace else None, supervised=True,
        launcher_rtt=args.launcher_rtt, connected=connected,
    ) as (url, host):
        if args.window:
            try:
                run_window(args.window, url, host, connected=connected)
            except KeyboardInterrupt:
                pass
            return
        if args.open:
            import webbrowser
            webbrowser.open(url)
        if args.test:
            test_page(args.test, url)
            return
        print(url, flush=True)
        try:
            threading.Event().wait()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
# ROCLIC
