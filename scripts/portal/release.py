# ROCLIC
"""Fetch exact public VIMP packages once, and fail closed on any digest mismatch."""
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen

VERSION = "0.1.10"
BASE = f"https://github.com/ROCLIC/VIMP/releases/download/v{VERSION}-alpha/"
DIGESTS = {
    "linux-x64.tar.gz": "4f86a77ada2c7ddba82ad5290126c53da19f55e6b6def057fe0c25eb016a43d8",
    "windows-x64.zip": "d5f2df0d70fe5955ab9552f6c1ba422d39c531dab924c390b320cdb91a1d24b6",
    "SHA256SUMS.txt": "7842a9cc6894e60ab9534d9383ddfc31911e0831a7fbfa81f3eb9e6f0f063983",
    "source.zip": "d90902b9cae5c708417c7da0723145d0fb061304363799f10162226171f4a2af",
}


# ROCLIC
def packages():
    cache = Path(__file__).resolve().parents[2] / "build" / "portal-packages"
    cache.mkdir(parents=True, exist_ok=True)
    for suffix, expected in DIGESTS.items():
        name = f"VIMP-{VERSION}-{suffix}"
        path = cache / name
        if not path.exists():
            with urlopen(BASE + name, timeout=120) as response:
                data = response.read(25 * 1024 * 1024 + 1)
        else:
            data = path.read_bytes()
        if sha256(data).hexdigest() != expected:
            raise ValueError("SHA-256 mismatch: " + name)
        if not path.exists():
            path.write_bytes(data)
        yield path


if __name__ == "__main__":
    for file in packages():
        print(file.name, file.stat().st_size, flush=True)
# ROCLIC
