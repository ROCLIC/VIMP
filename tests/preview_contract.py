# ROCLIC
"""Exercise the Windows preview contract without installing or executing a package."""
import io
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch
import unittest
import zipfile
from hashlib import sha256

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from build_setup import REQUIRED, validate_preview, verify_preview


class PreviewContract(unittest.TestCase):
    def setUp(self):
        self.paths = {path: path.encode() for path in REQUIRED if path != "python"}
        self.paths["runtime/python.exe"] = b"runtime"
        self.paths["examples/roleplay/resources/demo/server.lua"] = b"demo"
        self.hashes = {key: sha256(data).hexdigest() for key, data in self.paths.items()}
        self.hashes["python"] = self.hashes["runtime/python.exe"]

    def check(self):
        payload = io.BytesIO()
        prefix = "VIMP-0.1.11-windows-x64/"
        with zipfile.ZipFile(payload, "w") as archive:
            for key, data in self.paths.items():
                archive.writestr(prefix + key, data)
            archive.writestr(prefix + "sdk/nui/windows-x64/launcher.json",
                             json.dumps({"python": "runtime/python.exe", "files": self.hashes}))
        verify_preview(payload.getvalue())

    # ROCLIC
    def test_complete(self):
        self.check()

    def test_missing_digest_and_stale_server(self):
        for key in ("bin/vimp-server.exe", "bin/vimp-client.exe", "bin/vimp-resource.exe"):
            with self.subTest(key=key):
                saved = self.hashes.pop(key)
                with self.assertRaisesRegex(ValueError, "Incomplete portable launcher"):
                    self.check()
                self.hashes[key] = saved
        self.paths["bin/vimp-server.exe"] = b"changed"
        with self.assertRaisesRegex(ValueError, "Stale launcher"):
            self.check()

    @unittest.skipUnless(sys.platform == "win32", "Windows staging contract")
    def test_failed_suite_does_not_export(self):
        def stage(snapshot, output, *, preview):
            self.assertTrue(preview)
            self.assertEqual(snapshot.read_bytes(), b"input")
            output.mkdir()
            (output / "VIMP-Preview-Setup.exe").write_bytes(b"fixture")

        with TemporaryDirectory() as temp:
            package = Path(temp) / "source.zip"
            package.write_bytes(b"input")
            target = Path(temp) / "published"
            for failed in (0, 1):
                failure = subprocess.CalledProcessError(1, "suite")
                with patch("build_setup.build", side_effect=stage), patch(
                        "build_setup.subprocess.run", side_effect=[None] * failed + [failure]):
                    with self.assertRaises(subprocess.CalledProcessError):
                        validate_preview(package, target)
                self.assertFalse(target.exists())
                self.assertEqual(list(Path(temp).iterdir()), [package])

    def test_unlisted_files(self):
        for key, reason in (("runtime/extra.dll", "Incomplete portable tree"),
                            ("examples/roleplay/resources/extra/file", "Incomplete portable tree"),
                            ("examples/roleplay/client/second/file", "Unexpected client"),
                            ("bin/VIMP-client.exe", "Duplicate Windows")):
            with self.subTest(key=key):
                self.paths[key] = b"unexpected"
                with self.assertRaisesRegex(ValueError, reason):
                    self.check()
                del self.paths[key]


if __name__ == "__main__":
    unittest.main()
# ROCLIC
