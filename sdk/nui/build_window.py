# ROCLIC
"""Build the optional x64 WebView2 SDK window from a pinned local NuGet package."""
import argparse
import hashlib
import io
import json
import sys
import os
from pathlib import Path
import subprocess
import zipfile

SDK_SHA256 = "ce932a5fc2e49a050839434eec3d31f8ff0b7cb8e2ffcc79cb541b256f4b1f2b"
ASSEMBLIES = ("Microsoft.Web.WebView2.Core.dll", "Microsoft.Web.WebView2.WinForms.dll")


def build(package, destination):
    if os.name != "nt":
        raise RuntimeError("The WebView2 window requires Windows x64")
    compiler = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    if not compiler.is_file():
        raise FileNotFoundError("The 64-bit .NET Framework compiler is required")
    with package.open("rb") as stream:
        data = stream.read(32 * 1024 * 1024 + 1)
    if hashlib.sha256(data).hexdigest() != SDK_SHA256:
        raise ValueError("Expected Microsoft.Web.WebView2 1.0.4402.50")
    destination = destination.resolve()
    destination.mkdir(parents=True, exist_ok=False)
    # ROCLIC
    with zipfile.ZipFile(io.BytesIO(data)) as sdk:
        for entry in ("LICENSE.txt", "runtimes/win-x64/native/WebView2Loader.dll",
                      *("lib/net462/" + name for name in ASSEMBLIES)):
            with (destination / Path(entry).name).open("xb") as output:
                output.write(sdk.read(entry))
    executable = destination / "vimp-window.exe"
    subprocess.run([compiler, "/nologo", "/platform:x64", "/target:exe", "/warnaserror+",
                    "/optimize+", "/out:" + str(executable),
                    *("/reference:" + str(destination / name) for name in ASSEMBLIES),
                    Path(__file__).resolve().with_name("Window.cs")], check=True)
    return executable


def prepare_launcher(package, portable=False):
    root = Path(__file__).resolve().parents[2]
    python = root / "runtime/python.exe" if portable else Path(sys.executable).resolve(strict=True)
    if python.name != "python.exe" or not (root / "bin/vimp-launcher.exe").is_file():
        raise ValueError("Use python.exe in a trusted Windows installation of VIMP")

    def digest(path):
        with path.open("rb") as stream:
            hash_value = hashlib.sha256()
            for block in iter(lambda: stream.read(65536), b""):
                hash_value.update(block)
            return hash_value.hexdigest()

    files = {"python": digest(python)}
    if portable:
        for folder in ("runtime", "examples/roleplay/resources"):
            for path in sorted((root / folder).rglob("*")):
                if path.is_file():
                    files[path.relative_to(root).as_posix()] = digest(path)
        for name in ("bin/vimp-server.exe", "sdk/roleplay_demo.py", "services/game_invite.py",
                     "services/status_file.py", "services/private_file.py"):
            files[name] = digest(root / name)
    for name in ("bin/vimp-client.exe", "bin/vimp-resource.exe", "sdk/nui_preview.py",
                 "sdk/nui/bridge.js", "sdk/nui/windows.js",
                 *("examples/roleplay/client/rp/" + item for item in
                   ("resource.json", "client.lua", "index.html", "app.js", "theme.css"))):
        files[name] = digest(root / name)
    destination = root / "sdk/nui/windows-x64"
    executable = build(package, destination)
    for name in (*ASSEMBLIES, "WebView2Loader.dll", executable.name):
        files["sdk/nui/windows-x64/" + name] = digest(destination / name)
    with (destination / "launcher.json").open("x", encoding="utf-8") as output:
        json.dump({"python": "runtime/python.exe" if portable else str(python), "files": files}, output)
    return executable


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("destination", type=Path, nargs="?")
    parser.add_argument("--launcher", action="store_true", help="Prepare this installed Windows launcher")
    parser.add_argument("--portable", action="store_true", help="Bundle an installed VIMP runtime")
    args = parser.parse_args()
    if args.portable and not args.launcher:
        parser.error("--portable requires --launcher")
    if args.launcher == bool(args.destination):
        parser.error("Specify either a destination or --launcher")
    print(prepare_launcher(args.package, args.portable) if args.launcher else build(args.package, args.destination))
# ROCLIC
