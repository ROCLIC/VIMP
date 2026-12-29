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
import sys
import tempfile

DIGEST = "8c96466146da73e02c59508d56d92b379e7943fc46829c97d95bbd2d3d1b87af"
PREVIEWS = {
    "3ea256ada22d3e79779839435984c8b846488945dafedc8e6bfe350318bd5893": "f6d5885",
    "3d7369d4cb7fde143ddc537c61d4ff1677b38509db2411ed80f2f4dd875a2a2b": "51f9ad2",
    "dc1cdfe880090b93a16899d825de0dc1b735140b72a9bc47df7ad2970b80e659": "c51638a",
}
SOURCE = Path(__file__).resolve().parents[1] / "launcher/setup"


# Required by the portable Windows launcher, including files outside the two scanned trees.
REQUIRED = frozenset({
    "python", "bin/vimp-server.exe", "bin/vimp-client.exe", "bin/vimp-resource.exe",
    "sdk/roleplay_demo.py", "services/game_invite.py", "services/status_file.py",
    "services/private_file.py", "sdk/nui_preview.py", "sdk/nui/bridge.js", "sdk/nui/windows.js",
    *("sdk/nui/windows-x64/" + name for name in ("vimp-window.exe", "WebView2Loader.dll",
       "Microsoft.Web.WebView2.Core.dll", "Microsoft.Web.WebView2.WinForms.dll")),
    *("examples/roleplay/client/rp/" + name for name in
      ("resource.json", "client.lua", "index.html", "app.js", "theme.css")),
})


def verify_preview(payload):
    prefix = "VIMP-0.1.11-windows-x64/"
    with zipfile.ZipFile(io.BytesIO(payload)) as archive:
        members = [item.filename for item in archive.infolist() if not item.is_dir()]
        if len({name.casefold() for name in members}) != len(members):
            raise ValueError("Duplicate Windows archive member")
        paths = {name.removeprefix(prefix) for name in members if name.startswith(prefix)}
        manifest = json.loads(archive.read(prefix + "sdk/nui/windows-x64/launcher.json"))
        files = manifest["files"]
        if manifest["python"] != "runtime/python.exe" or not REQUIRED.issubset(files):
            raise ValueError("Incomplete portable launcher manifest")
        for folder in ("runtime/", "examples/roleplay/resources/"):
            actual = {name for name in paths if name.startswith(folder)}
            if not actual or actual != {name for name in files if name.startswith(folder)}:
                raise ValueError(f"Incomplete portable tree: {folder}")
        if any(name.startswith("examples/roleplay/client/") and
               not name.startswith("examples/roleplay/client/rp/") for name in paths):
            raise ValueError("Unexpected client resource")
        for name, expected in files.items():
            member = manifest["python"] if name == "python" else name
            if member not in paths or sha256(archive.read(prefix + member)).hexdigest() != expected:
                raise ValueError(f"Stale launcher manifest entry: {member}")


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
        verify_preview(payload)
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


def validate_preview(package, target):
    """Keep the executable and checksum private until both Windows suites succeed."""
    if os.name != "nt" or target.exists():
        raise ValueError("Use Windows and a new output directory")
    target.parent.mkdir(parents=True, exist_ok=True)
    tests = SOURCE.parents[1] / "tests"
    with tempfile.TemporaryDirectory(dir=target.parent, prefix="preview-check-") as work:
        stage = Path(work) / "output"
        # Run the suites against the exact input checked by build, even if the source moves.
        snapshot = Path(work) / "VIMP-0.1.11-windows-x64.zip"
        with package.open("rb") as stream:
            snapshot.write_bytes(stream.read(25 * 1024 * 1024 + 1))
        build(snapshot, stage, preview=True)
        setup = stage / "VIMP-Preview-Setup.exe"
        subprocess.run([sys.executable, "-B", tests / "portable_launcher.py", snapshot],
                       check=True, timeout=300)
        subprocess.run([sys.executable, "-B", tests / "setup_windows.py", "--preview", setup, snapshot],
                       check=True, timeout=300)
        stage.rename(target)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("output", type=Path)
    channel = parser.add_mutually_exclusive_group()
    channel.add_argument("--validate-preview", action="store_true",
                         help="Test the portable ZIP and installer before exporting a preview")
    channel.add_argument("--preview", action="store_true", help="Build a pinned portable-only preview")
    options = parser.parse_args()
    package = options.package.resolve(strict=True)
    output = options.output.resolve()
    if options.validate_preview:
        validate_preview(package, output)
    else:
        build(package, output, preview=options.preview)
# ROCLIC
