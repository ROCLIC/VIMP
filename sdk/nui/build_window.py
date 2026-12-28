# ROCLIC
"""Build the optional x64 WebView2 SDK window from a pinned local NuGet package."""
import argparse
import hashlib
import io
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


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    print(build(args.package, args.destination))
# ROCLIC
