# ROCLIC
"""Build, validate, publish to the existing Pages project and check production."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[1] / "dist/cloudflare"


def run(script, *args):
    subprocess.run([sys.executable, "-B", str(HERE / script), *args], check=True)


# ROCLIC
def publish(wrangler):
    if not __debug__:
        raise RuntimeError("Run without Python optimization")
    run("build.py")
    run("verify.py")
    if wrangler:
        cli = ["node", str(wrangler.resolve(strict=True))]
    else:
        npx = shutil.which("npx")
        if not npx:
            raise RuntimeError("Install Node.js with npm or pass --wrangler path/to/bin/wrangler.js")
        cli = [npx, "--yes", "wrangler@4.177.0"]
    with TemporaryDirectory() as work:
        subprocess.run([*cli, "pages", "deploy", str(OUT), "--project-name", "vimp-roclic",
                        "--branch", "main", "--commit-message", "VIMP portal ROCLIC"], cwd=work, check=True)
    run("verify.py", "--live", "--browser")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wrangler", type=Path)
    publish(parser.parse_args().wrangler)
# ROCLIC
