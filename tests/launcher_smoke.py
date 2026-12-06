# ROCLIC
import argparse
from ctypes import POINTER, WinDLL, WINFUNCTYPE, byref, cast, create_unicode_buffer, c_size_t, c_void_p
from ctypes import wintypes
import json
import pathlib
import socket
import subprocess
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


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-launcher-") as temporary:
        folder = pathlib.Path(temporary)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = json.loads(args.config.read_text(encoding="utf-8"))
        config.update(port=port, logLevel="info")
        config_path = folder / "server.json"
        config_path.write_text(json.dumps(config), encoding="utf-8")
        log = folder / "server.log"
        flags = subprocess.CREATE_NO_WINDOW
        with log.open("w", encoding="utf-8") as output:
            server = subprocess.Popen(
                [args.bin_dir / "vimp-server.exe", "--config", config_path, "--run-for-ms", "4500"],
                stdout=output, stderr=subprocess.STDOUT, creationflags=flags,
            )
        launcher = None
        window = None
        try:
            eventually(lambda: "Waiting for connections" in log.read_text(encoding="utf-8"))
            start = subprocess.STARTUPINFO()
            start.dwFlags |= subprocess.STARTF_USESHOWWINDOW
            launcher = subprocess.Popen([args.bin_dir / "vimp-launcher.exe"], startupinfo=start, cwd=folder)
            window = eventually(lambda: find_window(launcher.pid))
            button = eventually(lambda: user32.GetDlgItem(window, 1))
            port_field = user32.GetDlgItem(window, 102)
            name_field = user32.GetDlgItem(window, 103)
            status = user32.GetDlgItem(window, 105)
            assert port_field and name_field and status

            set_text(port_field, "0")
            send(window, 0x0111, 1, button)
            status_text = create_unicode_buffer(128)
            send(status, 0x000D, len(status_text), cast(status_text, c_void_p).value)
            assert "65535" in status_text.value and user32.IsWindowEnabled(button)

            set_text(port_field, str(port))
            set_text(name_field, 'Launch "test"\\')
            send(window, 0x0111, 1, button)
            assert not user32.IsWindowEnabled(button)
            eventually(lambda: "Client 1 connected" in log.read_text(encoding="utf-8"))
            assert server.wait(timeout=6) == 0
            eventually(lambda: user32.IsWindowEnabled(button))
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            assert launcher.wait(timeout=5) == 0
        finally:
            stop(server)
            if launcher is not None:
                stop(launcher)
    print("Launcher validated a port, opened the bundled client, and recovered after server shutdown")


if __name__ == "__main__":
    main()
# ROCLIC
