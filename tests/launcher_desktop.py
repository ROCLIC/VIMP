# ROCLIC
"""Run the Win32 focus probe away from the user's input desktop."""
from contextlib import contextmanager
from ctypes import (Structure, WinDLL, WinError, byref, create_unicode_buffer, sizeof,
                    wintypes as w)
from pathlib import Path
from subprocess import list2cmdline
from uuid import uuid4

from launcher_smoke import user32


class Startup(Structure):
    _fields_ = [("size", w.DWORD), ("reserved", w.LPWSTR), ("desktop", w.LPWSTR),
                ("title", w.LPWSTR), ("position", w.DWORD * 7), ("flags", w.DWORD),
                ("show", w.WORD), ("size2", w.WORD), ("reserved2", w.LPVOID),
                ("stdin", w.HANDLE), ("stdout", w.HANDLE), ("stderr", w.HANDLE)]


class Process(Structure):
    _fields_ = [("process", w.HANDLE), ("thread", w.HANDLE), ("pid", w.DWORD), ("tid", w.DWORD)]


kernel = WinDLL("kernel32", use_last_error=True)
kernel.CreateProcessW.argtypes = [w.LPCWSTR, w.LPWSTR, w.LPVOID, w.LPVOID, w.BOOL, w.DWORD,
                                  w.LPVOID, w.LPCWSTR, w.LPVOID, w.LPVOID]
kernel.WaitForSingleObject.argtypes = [w.HANDLE, w.DWORD]
kernel.GetExitCodeProcess.argtypes = [w.HANDLE, w.LPDWORD]
kernel.TerminateProcess.argtypes = [w.HANDLE, w.UINT]
kernel.CloseHandle.argtypes = [w.HANDLE]
user32.GetThreadDesktop.restype = user32.CreateDesktopW.restype = w.HANDLE
user32.GetThreadDesktop.argtypes = [w.DWORD]
user32.CreateDesktopW.argtypes = [w.LPCWSTR, w.LPCWSTR, w.LPVOID, w.DWORD, w.DWORD, w.LPVOID]
user32.SetThreadDesktop.argtypes = user32.CloseDesktop.argtypes = [w.HANDLE]


@contextmanager
def launcher_desktop():
    previous = user32.GetThreadDesktop(kernel.GetCurrentThreadId())
    if not previous:
        raise WinError()
    name = "VIMP-test-" + uuid4().hex
    desktop = user32.CreateDesktopW(name, None, None, 0, 0x10000000, None)
    if not desktop:
        raise WinError()
    try:
        if not user32.SetThreadDesktop(desktop):
            raise WinError()
        try:
            yield name
        finally:
            if not user32.SetThreadDesktop(previous):
                raise WinError()
    finally:
        if not user32.CloseDesktop(desktop):
            raise WinError()


# ROCLIC
@contextmanager
def isolated(desktop, folder, executable, *arguments):
    """STARTUPINFO.lpDesktop is not exposed by Python's subprocess API."""
    startup = Startup(size=sizeof(Startup), desktop=desktop, flags=1)
    child = Process()
    path = str(Path(executable).resolve(strict=True))
    cmd = create_unicode_buffer(list2cmdline([path, *arguments]))
    if not kernel.CreateProcessW(path, cmd, None, None, False, 0x08000000,
                                 None, str(folder), byref(startup), byref(child)):
        raise WinError()
    kernel.CloseHandle(child.thread)
    try:
        yield child
    finally:
        try:
            if kernel.WaitForSingleObject(child.process, 0) == 258:
                kernel.TerminateProcess(child.process, 1)
                if kernel.WaitForSingleObject(child.process, 3000) != 0:
                    raise RuntimeError("Could not stop isolated process")
        finally:
            kernel.CloseHandle(child.process)


def wait_for_exit(child, seconds):
    if kernel.WaitForSingleObject(child.process, seconds * 1000) != 0:
        raise TimeoutError("Isolated process did not exit")
    status = w.DWORD()
    if not kernel.GetExitCodeProcess(child.process, byref(status)):
        raise WinError()
    if status.value:
        raise RuntimeError(f"Isolated process exited with {status.value}")
# ROCLIC
