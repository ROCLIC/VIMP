# ROCLIC
"""Check names exposed by Windows UI Automation and native focus traversal."""
from ctypes import Structure, byref, sizeof, wintypes
import os
import shutil
from pathlib import Path
from unittest.mock import patch
from launcher_smoke import eventually, find_window, send, set_text, user32
from launcher_desktop import isolated, launcher_desktop, wait_for_exit


class Info(Structure):
    _fields_ = [("size", wintypes.DWORD), ("flags", wintypes.DWORD),
                ("active", wintypes.HWND), ("focus", wintypes.HWND),
                ("capture", wintypes.HWND), ("menu", wintypes.HWND),
                ("move", wintypes.HWND), ("caret", wintypes.HWND), ("rect", wintypes.RECT)]


def check_access(binary, root):
    with launcher_desktop() as desktop, patch.dict(os.environ, LOCALAPPDATA=str(root)):
        with isolated(desktop, root, binary / "vimp-launcher.exe", "--vimp-status-4") as child:
            window = eventually(lambda: find_window(child.pid))
            traverse(window, desktop, root, portable=(binary.parent / "runtime/python.exe").is_file())
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            wait_for_exit(child, 5)

        # Exercise a partial installation without touching the build or a real profile.
        partial = root / "partial"
        partial.mkdir()
        program = partial / "vimp-launcher.exe"
        shutil.copyfile(binary / program.name, program)
        with isolated(desktop, partial, program) as child:
            from ctypes import create_unicode_buffer, addressof
            window = eventually(lambda: find_window(child.pid))
            settings = eventually(lambda: user32.GetDlgItem(window, 304))
            send(window, 0x0111, 304, settings)

            def diagnostics():
                buf = create_unicode_buffer(2048)
                send(user32.GetDlgItem(window, 321), 0x000D, len(buf), addressof(buf))
                return buf.value

            assert "Falta el cliente" in diagnostics(), diagnostics()
            (partial / "vimp-client.exe").touch()
            send(window, 0x0111, 320, user32.GetDlgItem(window, 320))
            assert "archivo vacío" in diagnostics()
            shutil.copyfile(binary / "vimp-client.exe", partial / "vimp-client.exe")
            send(window, 0x0111, 320, user32.GetDlgItem(window, 320))
            report = diagnostics()
            assert "Cliente detectado" in report and "opcional" in report
            assert "VIMP-Setup.exe" not in report and "Descargas y reparación" in report
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            wait_for_exit(child, 5)


def check_footer(window):
    user32.GetClientRect.argtypes = [wintypes.HWND, wintypes.LPVOID]
    user32.GetWindowRect.argtypes = [wintypes.HWND, wintypes.LPVOID]
    user32.MapWindowPoints.argtypes = [wintypes.HWND, wintypes.HWND, wintypes.LPVOID, wintypes.UINT]
    area = wintypes.RECT()
    assert user32.GetClientRect(window, byref(area))
    for item in (105, 333, 334):
        box = wintypes.RECT()
        assert user32.GetWindowRect(user32.GetDlgItem(window, item), byref(box))
        user32.MapWindowPoints(None, window, byref(box), 2)
        assert 0 <= box.left < box.right <= area.right, item
        assert 0 <= box.top < box.bottom <= area.bottom, item


def traverse(window, desktop, root, *, portable):
    def field(item):
        return eventually(lambda: user32.GetDlgItem(window, item))

    thread = user32.GetWindowThreadProcessId(window, None)

    def focus():
        info = Info()
        info.size = sizeof(info)
        assert user32.GetGUIThreadInfo(thread, byref(info))
        return info.focus

    fields = [101, 102, 103, 104, 109, 1, 119, 113, 114, 115, 125, 126, 107, 106, 110, 124, 111, 112, 118, 122, 123]
    def key(item, code):
        assert user32.PostMessageW(field(item), 0x0100, code, 0)
        assert user32.PostMessageW(field(item), 0x0101, code, 0)

    def cycle(items):
        for item in [*items, items[0]]:
            handle = field(item)
            try:
                eventually(lambda: focus() == handle, timeout=2)
            except AssertionError as error:
                current = focus()
                actual = user32.GetDlgCtrlID(current) if current else None
                raise AssertionError(f"Expected focus on {item}, got {actual}") from error
            key(item, 9)
        eventually(lambda: focus() == field(items[1]))

    def click(item):
        send(window, 0x0111, item, field(item))

    def content(item):
        from ctypes import create_unicode_buffer, addressof
        value = create_unicode_buffer(2048)
        send(field(item), 0x000D, len(value), addressof(value))
        return value.value

    nav = [301, 302, 303, 304, 305]
    home = [129 if portable else 310, 314, 311, 312, 313]
    servers = [110, 124, 118, 122, 123, 111, 112, 101, 102, 103, 104, 109, 1, 119]
    account = [113, 114, 115, 125, 126]
    assert set(fields) == set(servers + [107, 106] + account)
    cycle(home + nav)
    check_footer(window)
    key(314, 9)
    eventually(lambda: focus() == field(311))
    key(311, 13)
    eventually(lambda: focus() == field(110))
    assert send(field(111), 0x0147) == 1 and user32.IsWindowEnabled(field(1))
    click(301)
    if portable:
        # Servers keeps the last filter. Return from Favorites to the directory.
        click(302)
        assert send(field(111), 0x014E, 0, 0) == 0
        send(window, 0x0111, (1 << 16) | 111, field(111))
    else:
        click(310)
    cycle(servers + nav + [107, 106])
    endpoint = content(101), content(102)
    set_text(field(110), "harbor")
    key(124, 0x72)  # F3
    eventually(lambda: focus() == field(110))
    assert send(field(110), 0x00B0) == len("harbor") << 16  # EM_GETSEL
    key(110, 0x1B)
    eventually(lambda: not content(110))
    assert focus() == field(110) and endpoint == (content(101), content(102))
    click(303)
    cycle(account + [315] + nav)
    click(304)
    eventually(lambda: focus() == field(320))
    key(320, 13)
    eventually(lambda: "Se revisó" in content(105))
    assert user32.IsWindowEnabled(field(1))
    cycle([320, 322, 323, 324, 325, 326, 327, 329, 328] + nav + [321, 335])
    assert "vimp-client.exe" in content(321)
    assert content(329) == "http://127.0.0.1:30201/panel" and user32.IsWindowEnabled(field(328))
    key(322, 0x77)
    cycle([330, 331] + nav + [332])
    set_text(field(330), "untrusted-argument")
    key(330, 13)
    eventually(lambda: "no permitido" in content(332))
    assert "untrusted-argument" not in content(332) and not content(330)
    for cmd, expected in [("cuenta", "denegado"), ("estado", "Cliente cerrado"),
                          ("ping", "sin muestra"), ("listas", "Favoritos: 0")]:
        set_text(field(330), cmd)
        click(331)
        assert expected in content(332)
    set_text(field(330), "limpiar")
    click(331)
    assert not content(332)
    key(330, 0x77)
    eventually(lambda: focus() == field(320))
    click(311)
    assert send(field(111), 0x0147) == 1
    click(301)
    click(312)
    assert send(field(111), 0x0147) == 2
    click(301)
    click(314)
    eventually(lambda: focus() == field(101))
    for origin in ("http://server.invalid", "https://example.invalid/path", "https://user@example.invalid",
                   "https://example.invalid/?id=test", "https://example.invalid:99999"):
        set_text(field(107), origin)
        click(304)
        assert not user32.IsWindowEnabled(field(328)) and "Revisa" in content(329)
        click(302)
    set_text(field(107), "https://community.example:30100/")
    click(304)
    assert content(329) == "https://community.example:30100/panel" and not user32.IsWindowEnabled(field(328))
    fields.extend(nav + home + [315, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 335])
    # ROCLIC
    handles = ",".join(str(field(item)) for item in fields)
    command = """
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient
foreach ($id in @(""" + handles + """)) {
    $element = [Windows.Automation.AutomationElement]::FromHandle([IntPtr]$id)
    $name = $element.Current.Name
    if ([string]::IsNullOrWhiteSpace($name)) {$name = "missing"}
    [IO.File]::AppendAllText((Join-Path $PWD "names.txt"), $name + [Environment]::NewLine)
}
"""
    shell = Path(os.environ["SystemRoot"]) / "System32/WindowsPowerShell/v1.0/powershell.exe"
    with isolated(desktop, root, shell, "-NoProfile", "-NonInteractive", "-Command", command) as child:
        wait_for_exit(child, 12)
    names = (root / "names.txt").read_bytes().splitlines()
    print(names)
    assert names[1:4] == [b"Puerto", b"Nombre del jugador", b"Modo de juego"]
    assert names[fields.index(311)] == b"Favoritos (0)"
    assert names[fields.index(312)] == b"Recientes (0)"
    assert b"missing" not in names
    assert len(names) == len(set(names)) == len(fields)
# ROCLIC
