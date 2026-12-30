# ROCLIC
import argparse
from ctypes import POINTER, WinDLL, WINFUNCTYPE, byref, cast, create_unicode_buffer, c_size_t, c_void_p
from ctypes import wintypes
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
import threading
import os
import pathlib
import re
import socket
import subprocess
import sys
import tempfile
import time

from load_smoke import stop


user32 = WinDLL("user32", use_last_error=True)
enum_callback = WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
user32.EnumWindows.argtypes = [enum_callback, wintypes.LPARAM]
user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, wintypes.LPDWORD]
user32.GetClassNameW.argtypes = [wintypes.HWND, wintypes.LPWSTR, wintypes.INT]
user32.GetDlgItem.argtypes = [wintypes.HWND, wintypes.INT]
user32.GetDlgItem.restype = wintypes.HWND
user32.IsWindowEnabled.argtypes = [wintypes.HWND]
user32.SendMessageTimeoutW.argtypes = [
    wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM, wintypes.UINT,
    wintypes.UINT, POINTER(c_size_t),
]
user32.SendMessageTimeoutW.restype = wintypes.LPARAM
user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]


def send(window, message, first=0, second=0):
    result = c_size_t()
    if not user32.SendMessageTimeoutW(window, message, first, second, 2, 1000, byref(result)):
        raise RuntimeError(f"Window message {message} failed")
    return result.value


def check_directory_validation(window):
    class Fixture(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_GET(self):
            self.send_response(200)
            self.send_header("Content-Length", str(len(self.server.payload)))
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(self.server.payload)

    select_view(window, 0)
    listing = user32.GetDlgItem(window, 108)
    refresh = user32.GetDlgItem(window, 106)
    entry = dict(id="dock", name="Muelle", host="127.0.0.1", port=30120)
    with HTTPServer(("127.0.0.1", 0), Fixture) as fixture:
        worker = threading.Thread(target=fixture.serve_forever, daemon=True)
        worker.start()
        try:
            set_text(user32.GetDlgItem(window, 107), f"http://127.0.0.1:{fixture.server_port}")
            for records, expected in (([entry], 1), ([entry, dict(entry, id="other")], 0),
                                      ([entry, dict(entry, port=30121)], 0),
                                      ([dict(entry, name="Muelle\u202e1")], 0),
                                      ([dict(entry, name="Muelle\x00oculto")], 0),
                                      ([dict(entry, host="224.0.0.1")], 0),
                                      ([dict(entry,tags=["test","test"])], 0),
                                      ([dict(entry,tags=["<invalid>"])], 0),
                                      ([dict(entry,tags=["tag"] * 9)], 0),
                                      (None, 0), ([entry], 1)):
                fixture.payload = json.dumps({"servers": records}).encode() if records else (
                    b'{"servers":[{"host":"127.0.0.1","name":"Dock","port":1,"port":2}]}')
                send(window, 0x0111, 106, refresh)
                eventually(lambda: user32.IsWindowEnabled(refresh))
                assert send(listing, 0x0146) == expected, records
            records = [dict(entry, id="s"+str(i), port=30120+i, players=n, capacity=10,
                            tags=["lago" if i==3 else "urbano"]) for i,n in enumerate((10, 3, 8, 9))]
            fixture.payload = json.dumps({"servers": records}).encode()
            send(window,0x0111,106,refresh)
            eventually(lambda: user32.IsWindowEnabled(refresh))
            search = user32.GetDlgItem(window,110)
            set_text(search,"URBANO")
            assert send(listing,0x0146) == 3
            send(window,0x0111,316,user32.GetDlgItem(window,316))
            assert send(listing,0x0147) == 2
            def detail():
                buf = create_unicode_buffer(1024)
                send(user32.GetDlgItem(window, 211), 0x000D, len(buf), cast(buf, c_void_p).value)
                return buf.value

            suggest = user32.GetDlgItem(window, 316)
            assert "2 plazas libres" in detail()
            set_text(search, "127.0.0.1:30120")
            assert send(listing, 0x0146) == 1 and not user32.IsWindowEnabled(suggest)
            send(listing, 0x014E, 0)
            send(window, 0x0111, (1 << 16) | 108, listing)
            assert "Completo" in detail()
            set_text(search,"#lago")
            assert send(listing,0x0146) == 1
            assert user32.IsWindowEnabled(suggest)
            send(window, 0x0111, 316, suggest)
            assert "1 plaza libre" in detail()
            fixture.payload = json.dumps({"servers": records[:3]}).encode()
            send(window, 0x0111, 106, refresh)
            eventually(lambda: user32.IsWindowEnabled(refresh))
            assert "Sin conexión" in detail() and "9/10" not in detail()
            assert not user32.IsWindowEnabled(suggest)
            set_text(search,"")
            set_text(user32.GetDlgItem(window,107),"http://127.0.0.1:2")
            assert send(listing,0x0146) == 0
        finally:
            fixture.shutdown()
            worker.join()


def find_window(process_id):
    found = None

    @enum_callback
    def inspect(window, _):
        nonlocal found
        owner = wintypes.DWORD()
        name = create_unicode_buffer(100)
        user32.GetWindowThreadProcessId(window, byref(owner))
        if owner.value == process_id and user32.GetClassNameW(window, name, len(name)):
            if name.value == "VimpLauncherWindow":
                found = window
                return False
        return True

    user32.EnumWindows(inspect, 0)
    return found


def set_text(control, text):
    value = create_unicode_buffer(text)
    assert send(control, 0x000C, 0, cast(value, c_void_p).value)


def eventually(check, timeout=6):
    deadline = time.monotonic() + timeout
    while not (result := check()):
        if time.monotonic() > deadline:
            raise AssertionError("Timed out waiting for the launcher or server")
        time.sleep(0.025)
    return result


def select_view(window, index):
    choices = user32.GetDlgItem(window, 111)
    assert choices and send(choices, 0x014E, index) == index
    send(window, 0x0111, (1 << 16) | 111, choices)


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    parser.add_argument("--services", type=pathlib.Path, required=True)
    parser.add_argument("--reference-bin-dir", type=pathlib.Path, help="Trusted earlier Windows launcher")
    args = parser.parse_args()
    if not __debug__:
        parser.error("Assertions required")
    with tempfile.TemporaryDirectory(prefix="vimp-launcher-") as temporary:
        folder = pathlib.Path(temporary)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = json.loads(args.config.read_text(encoding="utf-8"))
        config.update(port=port, logLevel="info")
        config_path = folder / "server.json"
        status_file = folder / "status.json"
        join_key = folder / "launcher.join-key"
        invite_tool = [sys.executable, args.services / "game_invite.py"]
        subprocess.run(invite_tool + ["keygen", join_key], check=True, timeout=5)
        config_path.write_text(json.dumps(config), encoding="utf-8")
        log = folder / "server.log"
        flags = subprocess.CREATE_NO_WINDOW
        with log.open("w", encoding="utf-8") as output:
            server = subprocess.Popen(
                [args.bin_dir / "vimp-server.exe", "--config", config_path, "--run-for-ms", "6500",
                 "--status-file", status_file, "--join-key", join_key],
                stdout=output, stderr=subprocess.STDOUT, creationflags=flags,
            )
        launcher = None
        directory = None
        window = None
        try:
            eventually(lambda: "Waiting for connections" in log.read_text(encoding="utf-8"))
            registry = [sys.executable, args.services / "directory_server.py", "--database", folder / "directory.sqlite"]
            token = subprocess.check_output(
                registry + ["enroll", "local", "VIMP test Élite", "127.0.0.1", str(port)],
                text=True, timeout=5,
            ).strip()
            registry_log = folder / "directory.log"
            with registry_log.open("w", encoding="utf-8") as output:
                directory = subprocess.Popen(
                    registry + ["serve", "--port", "0"], stdout=output, stderr=subprocess.STDOUT,
                    creationflags=flags,
                )
            listener = eventually(lambda: re.search(
                r"listening on 127\.0\.0\.1:(\d+)", registry_log.read_text(encoding="utf-8")
            ))
            origin = f"http://127.0.0.1:{listener[1]}"
            subprocess.run([sys.executable, args.services / "presence_agent.py", "--directory", origin,
                            "--status-file", status_file, "--once"],
                           env=dict(os.environ, VIMP_DIRECTORY_TOKEN=token), check=True, timeout=5)
            start = subprocess.STARTUPINFO()
            start.dwFlags |= subprocess.STARTF_USESHOWWINDOW
            profile = folder / "profile"
            settings_file = profile / "VIMP" / "launcher-servers.json"
            launcher_command = [args.bin_dir / "vimp-launcher.exe"]
            launcher_env = dict(os.environ, LOCALAPPDATA=str(profile))
            launcher = subprocess.Popen(launcher_command, startupinfo=start, cwd=folder, env=launcher_env)
            window = eventually(lambda: find_window(launcher.pid))
            button = eventually(lambda: user32.GetDlgItem(window, 1))
            def check_cards(favorites, recent):
                for item, title, count in ((311, "Favoritos", favorites), (312, "Recientes", recent)):
                    buf = create_unicode_buffer(64)
                    send(user32.GetDlgItem(window, item), 0x000D, len(buf), cast(buf, c_void_p).value)
                    assert buf.value == f"{title} ({count})", buf.value

            check_cards(0, 0)
            retries = user32.GetDlgItem(window, 335)
            assert send(retries, 0x0147) == 0
            assert send(retries, 0x014E, 3) == 3
            send(window, 0x0111, (1 << 16) | 335, retries)
            assert json.loads(settings_file.read_bytes())["publicRetries"] == 3
            port_field = user32.GetDlgItem(window, 102)
            name_field = user32.GetDlgItem(window, 103)
            status = user32.GetDlgItem(window, 105)
            assert port_field and name_field and status

            set_text(port_field, "0")
            send(window, 0x0111, 1, button)
            status_text = create_unicode_buffer(128)
            send(status, 0x000D, len(status_text), cast(status_text, c_void_p).value)
            assert "65535" in status_text.value and user32.IsWindowEnabled(button)

            directory_field = user32.GetDlgItem(window, 107)
            server_list = user32.GetDlgItem(window, 108)
            search_field = user32.GetDlgItem(window, 110)
            assert search_field
            set_text(directory_field, origin)
            set_text(search_field, "no hay servidor")
            send(window, 0x0111, 106, user32.GetDlgItem(window, 106))
            eventually(lambda: user32.IsWindowEnabled(user32.GetDlgItem(window, 106)))
            assert send(server_list, 0x0146) == 0 and not user32.IsWindowEnabled(server_list)
            for query in ("ELITE", f"127.0.0.1:{port}", f"{port} + ELITE", ""):
                set_text(search_field, query)
                assert send(server_list, 0x0146) == 1 and user32.IsWindowEnabled(server_list)
            assert send(server_list, 0x0146) == 1
            assert send(server_list, 0x014E, 0) == 0
            send(window, 0x0111, (1 << 16) | 108, server_list)
            set_text(search_field, "ELITE")
            assert send(server_list, 0x0147) == 0, "Filtering lost a visible server selection"
            refresh = user32.GetDlgItem(window, 106)
            send(window, 0x0111, 106, refresh)
            eventually(lambda: user32.IsWindowEnabled(refresh))
            assert send(server_list, 0x0147) == 0, "Refreshing lost the selected endpoint"
            endpoint = {"host": "127.0.0.1", "port": str(port)}
            set_text(search_field, "")
            send(window, 0x0111, 112, user32.GetDlgItem(window, 112))
            check_cards(1, 0)
            assert json.loads(settings_file.read_text(encoding="utf-8"))["favorites"] == [endpoint]
            select_view(window, 1)
            assert send(server_list, 0x0146) == 1
            assert send(server_list, 0x014E, 0) == 0
            send(window, 0x0111, (1 << 16) | 108, server_list)
            name = 'Launch "test"\\'
            set_text(name_field, name)
            invitation = subprocess.check_output(
                invite_tool + ["issue", "--key", join_key, "--status-file", status_file, "--name", name],
                text=True, timeout=5,
            ).strip()
            set_text(user32.GetDlgItem(window, 109), "incomplete")
            send(window, 0x0111, 1, button)
            assert user32.IsWindowEnabled(button)
            send(status, 0x000D, len(status_text), cast(status_text, c_void_p).value)
            assert "invitación" in status_text.value
            set_text(user32.GetDlgItem(window, 109), invitation)
            send(window, 0x0111, 1, button)
            assert not user32.IsWindowEnabled(button)
            saved = json.loads(settings_file.read_text(encoding="utf-8"))
            assert invitation not in json.dumps(saved)
            assert send(user32.GetDlgItem(window, 109), 0x000E) == 0
            check_cards(1, 1)
            assert saved["history"] == saved["favorites"] == [endpoint], saved
            eventually(lambda: f"[AUTH] Session 1 verified for {name}" in log.read_text(encoding="utf-8"))
            assert server.wait(timeout=6) == 0
            eventually(lambda: user32.IsWindowEnabled(button))
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            assert launcher.wait(timeout=5) == 0
            if args.reference_bin_dir:
                prior = args.reference_bin_dir.resolve(strict=True) / "vimp-launcher.exe"
                if prior.read_bytes() == launcher_command[0].read_bytes():
                    raise ValueError("Expected a different launcher build")
                launcher = subprocess.Popen([prior], startupinfo=start, cwd=folder, env=launcher_env)
                window = eventually(lambda: find_window(launcher.pid))
                retries = eventually(lambda: user32.GetDlgItem(window, 335))
                check_cards(1, 1)
                assert send(retries, 0x0147) == 3
                assert send(retries, 0x014E, 2) == 2
                send(window, 0x0111, (1 << 16) | 335, retries)
                assert user32.PostMessageW(window, 0x0010, 0, 0)
                assert launcher.wait(timeout=5) == 0
                assert json.loads(settings_file.read_bytes()) == dict(saved, publicRetries=2)
            launcher = subprocess.Popen(launcher_command, startupinfo=start, cwd=folder, env=launcher_env)
            window = eventually(lambda: find_window(launcher.pid))
            server_list = eventually(lambda: user32.GetDlgItem(window, 108))
            select_view(window, 2)
            assert send(server_list, 0x0146) == 1
            select_view(window, 1)
            assert send(server_list, 0x0146) == 1
            assert send(server_list, 0x014E, 0) == 0
            send(window, 0x0111, (1 << 16) | 108, server_list)
            retries = user32.GetDlgItem(window, 335)
            if args.reference_bin_dir:
                assert send(retries, 0x0147) == 2
                assert send(retries, 0x014E, 3) == 3
                send(window, 0x0111, (1 << 16) | 335, retries)
                assert json.loads(settings_file.read_bytes()) == saved
                print("Launcher profile round trip preserved favorites, history and choices")
            assert send(retries, 0x0147) == 3
            # A previous interrupted save may have left a file under a recycled process ID.
            stale = settings_file.with_name(f"{settings_file.name}.{launcher.pid}.tmp")
            check_cards(1, 1)
            stale.write_bytes(b"previous-save")
            original = settings_file.read_bytes()
            with settings_file.open("rb") as locked:
                assert send(retries, 0x014E, 5) == 5
                send(window, 0x0111, (1 << 16) | 335, retries)
                assert send(retries, 0x0147) == 3
                send(window, 0x0111, 112, user32.GetDlgItem(window, 112))
                check_cards(1, 1)
                assert locked.read() == original and settings_file.read_bytes() == original
                assert send(server_list, 0x0146) == 1
                assert stale.read_bytes() == b"previous-save"
                assert list(settings_file.parent.glob("launcher-servers.json.*.tmp")) == [stale]
            send(window, 0x0111, 112, user32.GetDlgItem(window, 112))
            assert send(server_list, 0x0146) == 0
            assert stale.read_bytes() == b"previous-save"
            assert list(settings_file.parent.glob("launcher-servers.json.*.tmp")) == [stale]
            saved = json.loads(settings_file.read_text(encoding="utf-8"))
            check_cards(0, 1)
            assert saved["publicRetries"] == 3 and len(saved["choices"]) == 4
            assert saved["favorites"] == [] and saved["history"] == [endpoint], saved
            check_directory_validation(window)
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            assert launcher.wait(timeout=5) == 0
            legacy = {k: v for k, v in saved.items() if k != "publicRetries"}
            for extra in ({}, {"publicRetries": 6}, {"publicRetries": True}, {"publicRetries": 2.5}):
                stored = json.dumps({**legacy, **extra}).encode()
                settings_file.write_bytes(stored)
                launcher = subprocess.Popen(launcher_command, startupinfo=start, cwd=folder, env=launcher_env)
                window = eventually(lambda: find_window(launcher.pid))
                retries = eventually(lambda: user32.GetDlgItem(window, 335))
                check_cards(0, 1)
                assert send(retries, 0x0147) == 0
                assert user32.PostMessageW(window, 0x0010, 0, 0)
                assert launcher.wait(timeout=5) == 0
                assert settings_file.read_bytes() == stored
        finally:
            stop(server)
            if launcher is not None:
                stop(launcher)
            if directory is not None:
                stop(directory)
    print("Launcher validated selection, invitation, favorites and history across a restart")


if __name__ == "__main__":
    main()
# ROCLIC
