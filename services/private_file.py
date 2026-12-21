# ROCLIC
"""Create new local files for the service account with restricted access."""
import os


def create_private(path):
    if os.name != "nt":
        return os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    import ctypes as c
    from ctypes import wintypes as w
    import msvcrt

    class Attributes(c.Structure):
        _fields_ = [("length", w.DWORD), ("descriptor", c.c_void_p), ("inherit", w.BOOL)]

    kernel = c.WinDLL("kernel32", use_last_error=True)
    convert = c.WinDLL("advapi32", use_last_error=True).ConvertStringSecurityDescriptorToSecurityDescriptorW
    convert.argtypes = [w.LPCWSTR, w.DWORD, c.POINTER(c.c_void_p), c.POINTER(w.DWORD)]
    convert.restype = w.BOOL
    create = kernel.CreateFileW
    create.argtypes = [w.LPCWSTR, w.DWORD, w.DWORD, c.POINTER(Attributes), w.DWORD, w.DWORD, w.HANDLE]
    create.restype = w.HANDLE
    kernel.LocalFree.argtypes = [c.c_void_p]
    kernel.LocalFree.restype = c.c_void_p
    kernel.CloseHandle.argtypes = [w.HANDLE]
    # ROCLIC
    descriptor = c.c_void_p()
    if not convert("D:P(A;;FA;;;OW)", 1, c.byref(descriptor), None):
        raise c.WinError(c.get_last_error())
    try:
        attributes = Attributes(c.sizeof(Attributes), descriptor, False)
        handle = create(os.path.abspath(path), 0x40000000, 0, c.byref(attributes), 1, 0x80, None)
        if handle == c.c_void_p(-1).value:
            raise c.WinError(c.get_last_error())
        try:
            return msvcrt.open_osfhandle(handle, os.O_WRONLY | os.O_BINARY)
        except OSError:
            kernel.CloseHandle(handle)
            raise
    finally:
        kernel.LocalFree(descriptor)
# ROCLIC
