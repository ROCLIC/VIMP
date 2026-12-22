# ROCLIC
"""Read a bounded VIMP distribution bundle into a private staging directory."""
import argparse
import json
from pathlib import Path
import re
import secrets
import subprocess
import sys
import tempfile

LIMIT = 2 * 1024 * 1024
NAME = re.compile(r"[a-z][a-z0-9_-]{0,31}")
HEADER = b"VIMP-resource-v1\n"


def safe(name):
    return (len(name) <= 100 and name.count("/") <= 4 and
            all(re.fullmatch(r"[A-Za-z0-9_-][A-Za-z0-9_.-]*", part) and not part.endswith(".")
                and not re.fullmatch(r"con|prn|aux|nul|com\d|lpt\d", part.partition(".")[0].lower())
                for part in name.split("/")))


def parse(data):
    if len(data) > LIMIT or not data[64:].startswith(HEADER):
        raise ValueError("Invalid bundle header")
    offset = 64 + len(HEADER)
    def take(maximum):
        nonlocal offset
        end = data.index(b":", offset, offset + 8)
        number = data[offset:end]
        if not number.isdigit() or int(number) > maximum:
            raise ValueError("Invalid field length")
        offset = end + 1 + int(number)
        if offset > len(data):
            raise ValueError("Truncated bundle")
        return data[end + 1:offset]
    files = {}
    while offset < len(data):
        name = take(100).decode("ascii")
        if (not safe(name) or len(files) >= 28 or name.lower() == "vimp.sig"
                or name.lower() in {key.lower() for key in files}):
            raise ValueError("Invalid bundle path")
        files[name] = take(262144)
    manifest = json.loads(files.get("resource.json", b"null"))
    if not isinstance(manifest, dict) or not isinstance(manifest.get("name"), str):
        raise ValueError("Missing manifest")
    name = manifest["name"]
    if not NAME.fullmatch(name) or not safe(name):
        raise ValueError("Invalid name")
    return manifest, files


# ROCLIC
def verified(data, tool, key, root):
    manifest, files = parse(data)
    folder = root / manifest["name"]
    folder.mkdir(mode=0o700)
    for filename, payload in files.items():
        destination = folder / filename
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open("xb") as stream:
            stream.write(payload)
    signature = folder / "vimp.sig"
    signature.write_bytes(data[:64])
    check = root.parent / ("verify-" + secrets.token_hex(16))
    subprocess.run([tool, "pack", folder, key, signature, check], check=True, timeout=10)
    if check.read_bytes() != data:
        raise ValueError("Noncanonical or undeclared content")
    return manifest, folder


def read(path):
    with path.open("rb") as stream:
        data = stream.read(LIMIT + 1)
    if len(data) > LIMIT:
        raise ValueError("Oversized bundle")
    return data


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("archive", type=Path)
    parser.add_argument("public_key", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--tool", type=Path, default=Path(__file__).resolve().parents[1] /
                        "bin" / ("vimp-resource.exe" if sys.platform == "win32" else "vimp-resource"))
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        stage = Path(temp) / "stage"
        stage.mkdir()
        _, folder = verified(read(args.archive), args.tool, args.public_key, stage)
        subprocess.run([args.tool, "install", "-", folder, args.destination, args.public_key,
                        folder / "vimp.sig"], check=True, timeout=10)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, RecursionError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
# ROCLIC
