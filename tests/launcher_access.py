# ROCLIC
"""Check names exposed by Windows UI Automation and native focus traversal."""
from ctypes import Structure, byref, sizeof, wintypes
import subprocess
from launcher_smoke import eventually, user32


class Info(Structure):
    _fields_ = [("size", wintypes.DWORD), ("flags", wintypes.DWORD),
                ("active", wintypes.HWND), ("focus", wintypes.HWND),
                ("capture", wintypes.HWND), ("menu", wintypes.HWND),
                ("move", wintypes.HWND), ("caret", wintypes.HWND), ("rect", wintypes.RECT)]


def check_access(window, field):
    thread = user32.GetWindowThreadProcessId(window, None)

    def focus():
        info = Info()
        info.size = sizeof(info)
        assert user32.GetGUIThreadInfo(thread, byref(info))
        return info.focus

    fields = [101, 102, 103, 104, 109, 1, 119, 113, 114, 115, 107, 106, 110, 111, 112, 118, 122, 123]
    for item in fields:
        handle = field(item)
        eventually(lambda: focus() == handle, timeout=2)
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
    Write-Output $name
}
"""
    names = subprocess.check_output(["powershell.exe", "-NoProfile", "-NonInteractive",
                                     "-Command", command], creationflags=subprocess.CREATE_NO_WINDOW,
                                    timeout=12).splitlines()
    print(names)
    assert names[1:4] == [b"Puerto", b"Nombre del jugador", b"Modo de juego"]
    assert b"missing" not in names
    assert len(set(names)) == len(fields)
# ROCLIC
