# ROCLIC
"""Assemble a clean portable LLVM-MinGW install with a private CPython runtime."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PYTHON_SHA256 = "9e35319bffedab8b36ad44d8f377cb4f1733bcec257a0b6d04d94f01486ddb38"
RUNTIME = ("python.exe", "python313.dll", "python3.dll", "python313.zip", "python313._pth",
           "vcruntime140.dll", "vcruntime140_1.dll", "LICENSE.txt", "_socket.pyd", "select.pyd",
           "_ctypes.pyd", "libffi-8.dll", "_queue.pyd", "unicodedata.pyd", "_decimal.pyd")


def assemble(output, package, python_zip):
    if hashlib.sha256(python_zip.read_bytes()).hexdigest() != PYTHON_SHA256:
        raise ValueError("Expected the official CPython 3.13.17 embeddable Windows x64 archive")
    version = (ROOT / "VERSION.txt").read_text(encoding="ascii").strip()
    stage = output / f"VIMP-{version}-windows-x64"
    stage.mkdir(parents=True, exist_ok=False)
    subprocess.run(["cmake", "--install", ROOT / "build/windows-mingw", "--prefix", stage], check=True)
    tool = Path(shutil.which("llvm-strip") or "").resolve(strict=True)
    for binary in (stage / "bin").glob("*.exe"):
        subprocess.run([tool, binary], check=True)
    for name in ("server", "client", "resource"):
        label = subprocess.check_output([stage / f"bin/vimp-{name}.exe", "--version"], text=True).strip()
        if label != f"VIMP {version} Alpha":
            raise ValueError("Rebuild before packaging")
    licenses = stage / "licenses"
    licenses.mkdir(exist_ok=True)
    for dep in ("gamenetworkingsockets", "spdlog", "nlohmann-json", "entt", "lua", "sol2", "miniaudio",
                "opus", "sqlite3", "openssl", "protobuf", "abseil", "fmt", "utf8-range"):
        source = ROOT / "vcpkg_installed/x64-mingw-release/share" / dep / "copyright"
        shutil.copyfile(source, licenses / (dep + ".txt"))
    llvm = tool.parents[1]
    shutil.copyfile(llvm / "LICENSE.TXT", licenses / "llvm.txt")
    for path in (llvm / "x86_64-w64-mingw32/share/mingw32").glob("COPYING*"):
        shutil.copyfile(path, licenses / path.name)
    if not (licenses / "COPYING.MinGW-w64-runtime.txt").is_file():
        raise ValueError("Missing MinGW license")
    for name in ("README.md", "CHANGELOG.md", "VERSION.txt", "scripts/INICIO.txt"):
        shutil.copyfile(ROOT / name, stage / Path(name).name)
    for path in (ROOT / "docs").glob("*.md"):
        shutil.copyfile(path, stage / "docs" / path.name)

    # ROCLIC
    with zipfile.ZipFile(python_zip) as archive:
        for member in RUNTIME:
            archive.extract(member, stage / "runtime")
    subprocess.run([sys.executable, "-I", "-S", "-B", stage / "sdk/nui/build_window.py",
                    package, "--launcher", "--portable"], check=True)
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    info = {"version": version, "code_commit": revision, "binary_toolchain": "LLVM-MinGW x64",
            "runtime": "CPython 3.13.17 (launcher subset)", "signed": False}
    (stage / "BUILD-INFO.json").write_text(json.dumps(info, indent=2), encoding="ascii")
    target = output / (stage.name + ".zip")
    with zipfile.ZipFile(target, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as bundle:
        for path in sorted(stage.rglob("*")):
            if path.is_symlink() or path.suffix.lower() in (".key", ".sqlite", ".pyc", ".log", ".pem"):
                raise ValueError("Unexpected file in installation")
            if path.is_file():
                bundle.write(path, path.relative_to(output))
    if target.stat().st_size > 25 * 1024 * 1024:
        raise ValueError("Archive exceeds the website limit")
    print(target, target.stat().st_size)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--webview", type=Path, required=True)
    parser.add_argument("--python-zip", type=Path, required=True)
    args = parser.parse_args()
    assemble(args.output.resolve(), args.webview.resolve(), args.python_zip.resolve())
# ROCLIC
