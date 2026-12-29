# ROCLIC
"""Build the offline installer from the pinned Alpha or an isolated preview ZIP."""
import argparse
import io
import json
import zipfile
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import tempfile

DIGEST = "8c96466146da73e02c59508d56d92b379e7943fc46829c97d95bbd2d3d1b87af"
PREVIEWS = {
    "3ea256ada22d3e79779839435984c8b846488945dafedc8e6bfe350318bd5893": "f6d5885",
    "3d7369d4cb7fde143ddc537c61d4ff1677b38509db2411ed80f2f4dd875a2a2b": "51f9ad2",
    "dc1cdfe880090b93a16899d825de0dc1b735140b72a9bc47df7ad2970b80e659": "c51638a",
}
SOURCE = Path(__file__).resolve().parents[1] / "launcher/setup"


def build(package, target, *, preview=False):
    compiler = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    if target.exists() or not compiler.is_file():
        raise ValueError("Expected a new output directory and the .NET Framework compiler")
    with package.open("rb") as stream:
        payload = stream.read(25 * 1024 * 1024 + 1)
    digest = sha256(payload).hexdigest()
    revision = PREVIEWS.get(digest, "") if preview else ""
    if (preview and not revision) or (not preview and digest != DIGEST):
        raise ValueError("Unexpected Windows x64 ZIP for the selected channel")
    if preview:
        with zipfile.ZipFile(io.BytesIO(payload)) as archive:
            prefix = "VIMP-0.1.11-windows-x64/"
            manifest = json.loads(archive.read(prefix + "sdk/nui/windows-x64/launcher.json"))
            for name, expected in manifest["files"].items():
                member = manifest["python"] if name == "python" else name
                if sha256(archive.read(prefix + member)).hexdigest() != expected:
                    raise ValueError(f"Stale launcher manifest entry: {member}")
    target.mkdir(parents=True)
    exe = target / ("VIMP-Preview-Setup.exe" if preview else "VIMP-Setup.exe")
    # ROCLIC
    with tempfile.TemporaryDirectory(prefix="vimp-installer-") as temp:
        root = Path(temp)
        (root / "VIMP.zip").write_bytes(payload)
        (root / "Release.cs").write_text(
            'namespace Vimp.Setup { static class Release { internal const string Sha256 = "' +
            digest + '"; internal const string Revision = "' + revision +
            '"; internal static readonly bool Preview = Revision.Length != 0; } }', encoding="ascii")
        subprocess.run([compiler, "/nologo", "/platform:x64", "/target:winexe", "/optimize+",
                        "/warnaserror+", "/codepage:65001", "/resource:VIMP.zip,VIMP.zip",
                        "/reference:System.IO.Compression.dll", "/reference:Microsoft.CSharp.dll",
                        "/win32manifest:" + str(SOURCE / "app.manifest"), "/out:" + str(exe),
                        "Release.cs", SOURCE / "Installation.cs", SOURCE / "Wizard.cs"], cwd=root, check=True)
    if exe.stat().st_size > 25 * 1024 * 1024:
        raise ValueError("Installer exceeds website size limit")
    subprocess.run([exe, "--verify"], timeout=30, check=True)
    checksum = sha256(exe.read_bytes()).hexdigest() + "  " + exe.name + "\n"
    (target / (exe.stem + "-SHA256.txt")).write_text(checksum, encoding="ascii", newline="\n")
    print(checksum.strip())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--preview", action="store_true", help="Build a pinned portable-only preview")
    options = parser.parse_args()
    build(options.package.resolve(strict=True), options.output.resolve(), preview=options.preview)
# ROCLIC
