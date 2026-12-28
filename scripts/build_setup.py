# ROCLIC
"""Build the offline installer only from the already verified public Windows ZIP."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import tempfile

DIGEST = "8c96466146da73e02c59508d56d92b379e7943fc46829c97d95bbd2d3d1b87af"
SOURCE = Path(__file__).resolve().parents[1] / "launcher/setup"


def build(package, target):
    compiler = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    if target.exists() or not compiler.is_file():
        raise ValueError("Expected a new output directory and the .NET Framework compiler")
    with package.open("rb") as stream:
        payload = stream.read(25 * 1024 * 1024 + 1)
    if sha256(payload).hexdigest() != DIGEST:
        raise ValueError("Expected VIMP 0.1.11 Alpha Windows x64")
    target.mkdir(parents=True)
    exe = target / "VIMP-Setup.exe"
    # ROCLIC
    with tempfile.TemporaryDirectory(prefix="vimp-installer-") as temp:
        root = Path(temp)
        (root / "VIMP.zip").write_bytes(payload)
        (root / "Release.cs").write_text(
            'namespace Vimp.Setup { static class Release { internal const string Sha256 = "' +
            DIGEST + '"; } }', encoding="ascii")
        subprocess.run([compiler, "/nologo", "/platform:x64", "/target:winexe", "/optimize+",
                        "/warnaserror+", "/codepage:65001", "/resource:VIMP.zip,VIMP.zip",
                        "/reference:System.IO.Compression.dll", "/reference:Microsoft.CSharp.dll",
                        "/win32manifest:" + str(SOURCE / "app.manifest"), "/out:" + str(exe),
                        "Release.cs", SOURCE / "Installation.cs", SOURCE / "Wizard.cs"], cwd=root, check=True)
    if exe.stat().st_size > 25 * 1024 * 1024:
        raise ValueError("Installer exceeds website size limit")
    subprocess.run([exe, "--verify"], timeout=30, check=True)
    checksum = sha256(exe.read_bytes()).hexdigest() + "  " + exe.name + "\n"
    (target / "VIMP-Setup-SHA256.txt").write_text(checksum, encoding="ascii", newline="\n")
    print(checksum.strip())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("output", type=Path)
    options = parser.parse_args()
    build(options.package.resolve(strict=True), options.output.resolve())
# ROCLIC
