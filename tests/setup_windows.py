# ROCLIC
"""Exercise the shipping setup wizard in portable mode on an isolated desktop."""
import argparse
from contextlib import contextmanager
from ctypes import byref, create_unicode_buffer, wintypes
from hashlib import sha256
import json
import os
import re
from pathlib import Path
import shutil
import stat
import subprocess
import tempfile
from unittest.mock import patch
import zipfile

from launcher_desktop import isolated, launcher_desktop, wait_for_exit
from launcher_smoke import enum_callback, eventually, send, user32
from launcher_account import text

user32.EnumChildWindows.argtypes = [wintypes.HWND, enum_callback, wintypes.LPARAM]
user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, wintypes.INT]


def locate(pid=None):
    result = []

    @enum_callback
    def inspect(hwnd, _):
        owner, title = wintypes.DWORD(), create_unicode_buffer(100)
        user32.GetWindowThreadProcessId(hwnd, byref(owner))
        user32.GetWindowTextW(hwnd, title, len(title))
        name = create_unicode_buffer(120)
        user32.GetClassNameW(hwnd, name, len(name))
        if (pid and owner.value == pid and title.value == "VIMP Launcher · ROCLIC") or (
                not pid and name.value == "VimpLauncherWindow"):
            result.append(hwnd)
        return True
    user32.EnumWindows(inspect, 0)
    return next(iter(result), None)


def controls(window):
    handles = []

    @enum_callback
    def collect(hwnd, _):
        handles.append(hwnd)
        return True
    user32.EnumChildWindows(window, collect, 0)
    return {text(handle): handle for handle in handles if user32.IsWindowEnabled(handle)}


@contextmanager
def wizard(desktop, exe, opener, *, revision):
    args = () if revision else ("--portable",)
    with isolated(desktop, exe.parent, exe, *args) as process:
        hwnd = eventually(lambda: locate(process.pid))

        def action(label, click=True):
            try:
                button = eventually(lambda: controls(hwnd).get(label), timeout=18)
            except AssertionError:
                raise AssertionError((label, list(controls(hwnd)))) from None
            if click:
                send(button, 0x00F5)
        if revision:
            action("VISTA PREVIA   /   " + revision, False)
        folder = "VIMP-preview-" + revision if revision else "VIMP-portable"
        action(str(exe.parent / folder / "Alpha-0.1.11"), False)
        action(opener)
        yield action
        wait_for_exit(process, 12)


def check(exe, archive, root, *, preview=False):
    assert subprocess.run([exe, "--verify"], timeout=15).returncode == 0
    setup = root / exe.name
    shutil.copyfile(exe, setup)
    revision = ""
    with zipfile.ZipFile(archive) as bundle:
        if preview:
            code = json.loads(bundle.read(archive.stem + "/BUILD-INFO.json"))["code_commit"]
            assert re.fullmatch("[0-9a-f]{40}", code)
            revision = code[:7]
        files = {Path(n).relative_to(archive.stem): sha256(bundle.read(n)).digest() for n in bundle.namelist()}
    assert len(files) == 210
    target = root / ("VIMP-preview-" + revision if preview else "VIMP-portable") / "Alpha-0.1.11"
    link = root / ("VIMP Preview " + revision + ".lnk" if preview else "VIMP Launcher 0.1.11.lnk")
    if preview:
        public = root / "VIMP-portable" / "Alpha-0.1.11"
        public.mkdir(parents=True)
        public_link = root / "VIMP Launcher 0.1.11.lnk"
        public_link.write_bytes(b"existing shortcut")
        (public / ".vimp-install").write_bytes(b"existing marker")

    def verify():
        assert link.is_file()
        assert all(sha256((target / key).read_bytes()).digest() == digest for key, digest in files.items())

    # ROCLIC
    with launcher_desktop() as desktop, patch.dict(os.environ, LOCALAPPDATA=str(root)):
        link.mkdir()
        with wizard(desktop, setup, "Instalar", revision=revision) as action:
            action("No se pudo completar la operación", False)
            action("Cerrar")
        assert link.is_dir() and not target.exists() and not list(target.parent.glob("Nueva-*"))
        link.rmdir()
        with wizard(desktop, setup, "Instalar", revision=revision) as action:
            action("VIMP está listo", False)
            verify()
            action("Abrir VIMP")
        launcher = eventually(locate)
        assert user32.PostMessageW(launcher, 0x0010, 0, 0)
        eventually(lambda: not locate())
        script = Path("sdk/roleplay_demo.py")
        (target / script).write_bytes(b"fixture")
        old_link = root / "original.lnk"
        link.rename(old_link)
        link.mkdir()
        with wizard(desktop, setup, "Reparar", revision=revision) as action:
            action("No se pudo completar la operación", False)
            action("Cerrar")
        assert (target / script).read_bytes() == b"fixture" and link.is_dir()
        link.rmdir()
        old_link.rename(link)
        with wizard(desktop, setup, "Reparar", revision=revision) as action:
            action("VIMP está listo", False)
            verify()
            action("Cerrar")
        prior, = target.parent.glob("Anterior-*")
        assert (prior / script).read_bytes() == b"fixture"
        (target / script).chmod(stat.S_IREAD)
        try:
            with wizard(desktop, setup, "Desinstalar", revision=revision) as action:
                action("Sí, desinstalar")
                action("No se pudo completar la operación", False)
                action("Cerrar")
            verify()
            assert (target / ".vimp-install").is_file()
        finally:
            (target / script).chmod(stat.S_IWRITE)
        extra = target / "personal.txt"
        extra.write_text("personal")
        (target / script).write_bytes(b"custom")
        with wizard(desktop, setup, "Desinstalar", revision=revision) as action:
            action("Sí, desinstalar")
            action("Desinstalación finalizada", False)
            action("Cerrar")
        assert extra.read_text() == "personal" and (target / script).read_bytes() == b"custom"
        assert not link.exists() and not (target / "bin/vimp-launcher.exe").exists()
        with wizard(desktop, setup, "Reparar", revision=revision) as action:
            action("No se pudo completar la operación", False)
            action("Cerrar")
        assert extra.read_text() == "personal" and (target / script).read_bytes() == b"custom"
    if preview:
        assert public_link.read_bytes() == b"existing shortcut"
        assert (public / ".vimp-install").read_bytes() == b"existing marker"
        assert list(public.iterdir()) == [public / ".vimp-install"]
    print("Setup passed: install, rollback, 210 hashes, shortcut, launch, repair, read-only refusal, retained edits, uninstall and ownership refusal")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    parser = argparse.ArgumentParser()
    parser.add_argument("exe", type=Path)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--preview", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="VIMP instalación ") as tmp:
        check(args.exe.resolve(strict=True), args.archive.resolve(strict=True), Path(tmp), preview=args.preview)
# ROCLIC
