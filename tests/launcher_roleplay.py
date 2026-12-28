# ROCLIC
"""Drive the installed launcher and its real local roleplay window on a private desktop."""
from ctypes import create_unicode_buffer, wintypes
import os
from pathlib import Path
import secrets
import shutil
import subprocess
import sys
import threading
from unittest.mock import patch

from directory_server import AccountInvitations, DirectoryHTTPServer
from directory_store import DirectoryStore
import nui_preview as sdk
from launcher_account import text
from launcher_desktop import isolated, launcher_desktop, wait_for_exit
from launcher_smoke import enum_callback, eventually, find_window, send, set_text, user32


def roleplay_form():
    found = None
    user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, wintypes.INT]

    @enum_callback
    def inspect(window, _):
        nonlocal found
        title, name = create_unicode_buffer(80), create_unicode_buffer(128)
        user32.GetWindowTextW(window, title, len(title))
        user32.GetClassNameW(window, name, len(name))
        if title.value == "VIMP" and name.value.startswith("WindowsForms10.Window"):
            found = window
            return False
        return True

    user32.EnumWindows(inspect, 0)
    return found


def prepare(root, bins, package):
    source = Path(__file__).resolve().parents[1]
    base = root / "VIMP local"
    (base / "bin").mkdir(parents=True)
    for executable in ("vimp-launcher.exe", "vimp-resource.exe", "vimp-client.exe"):
        shutil.copyfile(bins / executable, base / "bin" / executable)
    for name in ("nui_preview.py", "nui/build_window.py", "nui/Window.cs", "nui/bridge.js", "nui/windows.js"):
        destination = base / "sdk" / name
        destination.parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(source / "sdk" / name, destination)
    shutil.copytree(source / "examples/roleplay/client", base / "examples/roleplay/client")
    subprocess.run([sys.executable, "-I", "-S", "-B", base / "sdk/nui/build_window.py",
                    package, "--launcher"], cwd=root, check=True, timeout=15)
    return base


def check_cancelled_preparation(bins, folder):
    reader, writer = os.pipe()
    with os.fdopen(reader, "r") as source, os.fdopen(writer, "wb") as parent, patch.object(sys, "stdin", source):
        parent.write(b"a" * 112 + b"\nvisitor\n")
        parent.flush()
        ticket, account, connected = sdk.launcher_handoff("123-1")
        assert connected() and account == "visitor"
        inspect = sdk._inspect

        def cancelled(tool, path):
            packet = inspect(tool, path)
            parent.close()
            return packet

        with patch.object(sdk, "_inspect", cancelled):
            try:
                with sdk.preview(bins / "vimp-resource.exe", folder, bridge=True, ticket=ticket,
                                 live=(bins / "absent.exe", 1, account), connected=connected):
                    raise AssertionError("Unexpected session after cancellation")
            except sdk.LauncherClosed:
                assert not connected()
        # The same pipe can close while waiting for the client greeting.
        sdk.run_window(bins / "absent.exe", "", None, connected=connected)


def check_launcher(root, bins, package, port, status, key, log):
    base = prepare(root, bins, package)
    check_cancelled_preparation(bins, base / "examples/roleplay/client/rp")
    store = DirectoryStore(root / "directory.sqlite")
    bindings = root / "bindings.json"
    bindings.write_text('{"visitor":20}', encoding="ascii")
    password = secrets.token_urlsafe(24)
    with DirectoryHTTPServer(("127.0.0.1", 0), store) as service:
        service.players.set_password("visitor", password)
        service.game = AccountInvitations(store, key, status, bindings)
        worker = threading.Thread(target=service.serve_forever, daemon=True)
        worker.start()
        try:
            with launcher_desktop() as desktop, patch.dict(os.environ, LOCALAPPDATA=str(root),
                                                            TEMP=str(root), TMP=str(root)):
                os.environ.pop("VIMP_SCRIPTGUARD_CLIENT_RESOURCES", None)
                with patch.dict(os.environ, VIMP_SCRIPTGUARD_CLIENT_RESOURCES=str(base)):
                    with isolated(desktop, root, base / "bin/vimp-launcher.exe") as guarded:
                        window = eventually(lambda: find_window(guarded.pid))
                        send(window, 0x0111, 128, eventually(lambda: user32.GetDlgItem(window, 128)))
                        assert "ScriptGuard" in text(user32.GetDlgItem(window, 105))
                        assert user32.PostMessageW(window, 0x0010, 0, 0)
                        wait_for_exit(guarded, 5)
                with isolated(desktop, root, base / "bin/vimp-launcher.exe") as launcher:
                    drive(launcher, base, port, service, password, log)
        finally:
            service.shutdown()
            worker.join()


# ROCLIC
def drive(launcher, base, port, service, password, log):
    window = eventually(lambda: find_window(launcher.pid))

    def control(identifier):
        return eventually(lambda: user32.GetDlgItem(window, identifier))

    def click(identifier):
        assert user32.IsWindowEnabled(control(identifier))
        send(window, 0x0111, identifier, control(identifier))

    def enabled():
        return user32.IsWindowEnabled(control(128))

    def login():
        set_text(control(114), password)
        click(115)
        eventually(enabled)

    assert not enabled()
    set_text(control(107), f"http://127.0.0.1:{service.server_port}")
    set_text(control(113), "visitor")
    set_text(control(102), str(port))
    login()
    send(control(104), 0x014E, 1)
    click(128)
    assert "Observar" in text(control(105)) and enabled()
    send(control(104), 0x014E, 0)
    script = base / "examples/roleplay/client/rp/app.js"
    original = script.read_bytes()
    script.write_bytes(original + b"\n")
    click(128)
    eventually(enabled)
    assert "SDK" in text(control(105)) and not roleplay_form()
    script.write_bytes(original)
    extra = script.parent.parent / "other"
    extra.mkdir()
    click(128)
    eventually(enabled)
    assert "SDK" in text(control(105)) and not roleplay_form()
    extra.rename(base / "unused")
    before = log.read_text().count("Client requested disconnect")
    assert log.read_text().count("verified for visitor") == before
    for turn, action in enumerate(("window", "logout", "launcher"), 1):
        click(128)
        assert not user32.IsWindowEnabled(control(127)) and not user32.IsWindowEnabled(control(1))
        form = eventually(roleplay_form, timeout=12)
        eventually(lambda: "ms" in text(control(121)))
        eventually(lambda: log.read_text().count("verified for visitor") == before + turn)
        if action == "window":
            assert user32.PostMessageW(form, 0x0010, 0, 0)
            eventually(enabled, timeout=15)
            assert "Sesión cerrada" in text(control(105)), (text(control(105)), log.read_text()[-400:])
        elif action == "logout":
            click(115)
            eventually(lambda: user32.IsWindowEnabled(control(115)) and user32.IsWindowEnabled(control(1)),
                       timeout=15)
            assert not enabled()
            login()
        else:
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            wait_for_exit(launcher, 23)
        eventually(lambda: log.read_text().count("Client requested disconnect") == before + turn)
        assert not roleplay_form() and not list(base.parent.glob("vimp-webview-*"))
# ROCLIC
