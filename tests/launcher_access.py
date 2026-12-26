# ROCLIC
"""Check names exposed by Windows UI Automation and native focus traversal."""
from ctypes import Structure, byref, sizeof, wintypes
import os
from pathlib import Path
from unittest.mock import patch
from launcher_smoke import eventually, find_window, user32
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
            traverse(window, desktop, root)
            assert user32.PostMessageW(window, 0x0010, 0, 0)
            wait_for_exit(child, 5)


def traverse(window, desktop, root):
    def field(item):
        return eventually(lambda: user32.GetDlgItem(window, item))

    thread = user32.GetWindowThreadProcessId(window, None)

    def focus():
        info = Info()
        info.size = sizeof(info)
        assert user32.GetGUIThreadInfo(thread, byref(info))
        return info.focus

    fields = [101, 102, 103, 104, 109, 1, 119, 113, 114, 115, 125, 126, 107, 106, 110, 124, 111, 112, 118, 122, 123]
    for item in fields:
        handle = field(item)
        try:
            eventually(lambda: focus() == handle, timeout=2)
        except AssertionError as error:
            current = focus()
            actual = user32.GetDlgCtrlID(current) if current else None
            raise AssertionError(f"Expected focus on {item}, got {actual}") from error
        assert user32.PostMessageW(handle, 0x0100, 9, 0)
        assert user32.PostMessageW(handle, 0x0101, 9, 0)
    eventually(lambda: focus() == field(101))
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
    assert b"missing" not in names
    assert len(names) == len(set(names)) == len(fields)
# ROCLIC
