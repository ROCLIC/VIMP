# ROCLIC
"""Direct and saved destination journeys against the dedicated on loopback."""
import argparse
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile

from launcher_smoke import eventually, find_window, send, set_text, stop, user32
from launcher_account import text
from launcher_access import check_access


def run(binary, quick, close_active=False):
    with tempfile.TemporaryDirectory(prefix="vimp-quick-") as folder:
        root = Path(folder)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = root / "server.json"
        config.write_text(json.dumps({"port": port, "host": "127.0.0.1", "logLevel": "info"}))
        info = subprocess.STARTUPINFO()
        info.dwFlags = subprocess.STARTF_USESHOWWINDOW

        def open_launcher(*args):
            return subprocess.Popen([binary / "vimp-launcher.exe", *args], cwd=root, startupinfo=info,
                                    env=dict(os.environ, LOCALAPPDATA=folder))

        def field(identifier):
            return eventually(lambda: user32.GetDlgItem(window, identifier))

        def click(identifier):
            send(window, 0x0111, identifier, field(identifier))

        if quick:
            check_access(binary, root)
        launcher = open_launcher("--vimp-status-4")
        server = None
        try:
            window = eventually(lambda: find_window(launcher.pid))
            assert "update.pub" in text(field(105))
            for identifier, value in [(101, "127.0.0.2"), (102, "0"), (103, "Guest")]:
                set_text(field(109), "previous")
                set_text(field(identifier), value)
                assert send(field(109), 0x000E) == 0 and user32.IsWindowEnabled(field(1))
            click(1)
            assert "65535" in text(field(105))
            set_text(field(107), "http://invalid/")
            click(106)
            eventually(lambda: "HTTPS" in text(field(105)))
            set_text(field(101), "127.0.0.1")
            set_text(field(102), str(port))
            if quick:
                assert not user32.IsWindowEnabled(field(120))
                preferences = {104: 1, 118: 2, 122: 5, 123: 1}
                for identifier, value in preferences.items():
                    assert send(field(identifier), 0x014E, value) == value
                    send(window, 0x0111, (1 << 16) | identifier, field(identifier))
                click(119)
                assert user32.IsWindowEnabled(field(120))
                user32.PostMessageW(window, 0x0010, 0, 0)
                assert launcher.wait(timeout=5) == 0
                launcher = open_launcher()
                window = eventually(lambda: find_window(launcher.pid))
                set_text(field(102), "0")
                for identifier, value in preferences.items():
                    assert send(field(identifier), 0x0147) == value
                set_text(field(109), "previous")
                click(120)
                assert send(field(109), 0x000E) == 0 and user32.IsWindowEnabled(field(1))
                set_text(field(102), "0")
            # ROCLIC
            log = root / "server.log"
            with log.open("wb") as output:
                server = subprocess.Popen([binary / "vimp-server.exe", "--config", config,
                                           "--world", "empty", "--run-for-ms", "3200"],
                                          stdout=output, stderr=subprocess.STDOUT, cwd=root,
                                          creationflags=subprocess.CREATE_NO_WINDOW)
            eventually(lambda: "Waiting for connections" in log.read_text(encoding="utf-8"))
            assert text(field(121)) == "Ping sin muestra"
            assert not user32.IsWindowEnabled(field(333)) and not text(field(334))
            if not quick:
                assert send(field(335), 0x014E, 2) == 2
            click(120 if quick else 1)
            assert text(field(102)) == str(port)
            assert not user32.IsWindowEnabled(field(1))
            eventually(lambda: "[PLAYER] Client 1 connected" in log.read_text(encoding="utf-8"))
            eventually(lambda: text(field(121)).endswith(" ms"), timeout=3)
            print(text(field(121)))
            assert text(field(334)) == "Sesión activa" and user32.IsWindowEnabled(field(333))
            if close_active:
                assert user32.PostMessageW(window, 0x0010, 0, 0)
                assert launcher.wait(timeout=5) == 0
                eventually(lambda: "[PLAYER] Client 1 disconnected" in log.read_text(encoding="utf-8"))
                assert server.poll() is None
                assert server.wait(timeout=6) == 0
                return
            if not quick:
                click(333)
                assert not user32.IsWindowEnabled(field(333))
                eventually(lambda: "[PLAYER] Client 1 disconnected" in log.read_text(encoding="utf-8"))
                eventually(lambda: text(field(105)) == "Sesión cerrada.")
                assert server.poll() is None and not text(field(334))
            assert server.wait(timeout=6) == 0
            eventually(lambda: user32.IsWindowEnabled(field(1)))
            assert text(field(121)) == "Ping sin muestra"
            assert not user32.IsWindowEnabled(field(333)) and not text(field(334))
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            assert launcher.wait(timeout=5) == 0
        finally:
            if server:
                stop(server)
            stop(launcher)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--quick-only", action="store_true")
    args = parser.parse_args()
    run(args.bin_dir.resolve(), True)
    if not args.quick_only:
        run(args.bin_dir.resolve(), False)
        run(args.bin_dir.resolve(), False, close_active=True)
# ROCLIC
