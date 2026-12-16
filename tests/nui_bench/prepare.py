# ROCLIC
"""Build two isolated local comparison hosts. Never package these benchmark dependencies."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import urllib.request
import zipfile

PACKAGES = {
    "cefsharp.winforms/158.0.70": "310466395767FBECA7B8F7D3B7E51E4BDC2AAAE1279244AEFAEC49BE73E40121",
    "cefsharp.common/158.0.70": "8234F6C4DB7AA7F2195AFBC5F889D43AB19E227276380B33C66F238D7ADF88B3",
    "microsoft.web.webview2/1.0.4402.50": "CE932A5FC2E49A050839434EEC3D31F8FF0B7CB8E2FFCC79CB541B256F4B1F2B",
    "chromiumembeddedframework.runtime.win-x64/158.0.7":
        "49FA6A4AAB2520876C5C6DE5B87B5AF7F5E1EB0CC43B3CF75210A5491488E212",
}


def prepare(cache):
    cache.mkdir(parents=True, exist_ok=True)
    host = cache / "bin"
    host.mkdir(exist_ok=True)
    references = []
    for key, digest in PACKAGES.items():
        name = key.replace("/", ".") + ".nupkg"
        local = cache / name
        if not local.exists():
            urllib.request.urlretrieve(f"https://api.nuget.org/v3-flatcontainer/{key}/{name}", local)
        with local.open("rb") as stream:
            if hashlib.file_digest(stream, "sha256").hexdigest().upper() != digest:
                raise ValueError("Checksum mismatch for " + name)
        # ROCLIC
        with zipfile.ZipFile(local) as package:
            for path in package.namelist():
                dest = host / Path(path).name
                if path.startswith("lib/net462/") and path.endswith(".dll") and "Wpf" not in path:
                    references.append("/reference:" + str(dest))
                elif path.startswith("CEF/win-x64/locales/"):
                    dest = host / "locales" / Path(path).name
                elif not path.startswith(("CefSharp/x64/", "runtimes/win-x64/native/")):
                    continue
                dest.parent.mkdir(exist_ok=True)
                dest.write_bytes(package.read(path))
    compiler = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    subprocess.run([compiler, "/nologo", "/platform:x64", "/target:exe",
                    "/out:" + str(host / "Host.exe"), *references,
                    Path(__file__).with_name("Host.cs")], check=True)


if __name__ == "__main__":
    prepare(Path(sys.argv[1]).resolve())
# ROCLIC
