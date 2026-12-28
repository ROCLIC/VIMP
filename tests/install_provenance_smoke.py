# ROCLIC
"""Check that an installed VIMP tree contains its provenance records."""

from argparse import ArgumentParser
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
from urllib.parse import unquote, urlsplit


PROVENANCE_FILES = (
    "LICENSE.md",
    "examples/roleplay/README.md",
    "docs/SCRIPTGUARD.md",
    "docs/SDK.md",
    "docs/RESOURCES.md",
    "docs/RESOURCE_SYSTEM.md",
    "docs/SCRIPTING.md",
    "docs/LUA_API.md",
    "sdk/roleplay_demo.py",
    "sdk/nui_preview.py",
    "sdk/nui/Window.cs",
    "sdk/nui/build_window.py",
    "THIRD_PARTY.md",
    "THIRD_PARTY_NOTICES.md",
    "licenses/fonts/barlow-condensed-LICENSE.txt",
    "licenses/fonts/inter-LICENSE.txt",
    "cmake/vcpkg-ports/LICENSE.txt",
    "cmake/vcpkg-ports/README.md",
    "cmake/vcpkg-ports/gamenetworkingsockets/portfile.cmake",
    "cmake/vcpkg-ports/gamenetworkingsockets/vcpkg.json",
)
LINKS = re.compile(r"\[[^\]]+\]\(([^ )]+)\)")


# ROCLIC
def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--cmake", required=True)
    parser.add_argument("--build-dir", required=True)
    parser.add_argument("--source-dir", type=Path, required=True)
    parser.add_argument("--config", default="")
    args = parser.parse_args()

    with TemporaryDirectory(prefix="VIMP install ") as directory:
        install_dir = Path(directory)
        command = [args.cmake, "--install", args.build_dir, "--prefix", directory]
        if args.config:
            command.extend(["--config", args.config])
        subprocess.run(command, check=True)

        for relative_path in PROVENANCE_FILES:
            installed = install_dir / relative_path
            original = args.source_dir / relative_path
            if not installed.is_file():
                raise AssertionError(f"Missing installed provenance file: {relative_path}")
            if installed.read_bytes() != original.read_bytes():
                raise AssertionError(f"Installed provenance differs from its source: {relative_path}")
            if installed.suffix == ".md":
                for link in LINKS.findall(installed.read_text(encoding="utf-8")):
                    url = urlsplit(link)
                    if not url.scheme and not url.netloc and url.path:
                        target = installed.parent / unquote(url.path)
                        if not target.exists():
                            raise AssertionError(f"Broken local link in {relative_path}: {link}")

    print("Installed provenance files and their local links verified.")


if __name__ == "__main__":
    main()
# ROCLIC
