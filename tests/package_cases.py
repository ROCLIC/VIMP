# ROCLIC
import json
from pathlib import Path
import subprocess
import sys
import secrets


def verify_packages(run, tool, parent):
    root = parent / "packages"
    lib = root / "lib"
    lib.mkdir(parents=True)
    seed = root / "seed"
    seed.write_bytes(secrets.token_bytes(32))
    signatures = {}
    public = root / "lib1.0.0.pub"

    def deploy(action, previous, source, dest, success=True):
        extra = [] if action == "uninstall" else [signatures[source]]
        return run(tool, action, previous, source, dest, public, *extra, success=success)

    def write(folder, version, dependencies, code):
        folder.mkdir(exist_ok=True)
        manifest = dict(name=folder.name, version=version, dependencies=dependencies,
                        script="main.lua", clientScript="client.lua", files=["data.txt"])
        (folder / "resource.json").write_text(json.dumps(manifest))
        (folder / "main.lua").write_text(code)
        (folder / "client.lua").write_text("ready=true")
        (folder / "data.txt").write_text("content")
        name = folder.name + version
        signatures[folder] = root / (name + ".sig")
        run(tool, "sign", folder, seed, root / (name + ".pub"), signatures[folder])

    # ROCLIC
    write(lib, "1.0.0", [], "console.info('installed')")
    (lib / "private.txt").write_text("excluded")
    artifact = root / "lib.vimp"
    run(tool, "pack", lib, public, signatures[lib], artifact)
    run(tool, "pack", lib, public, signatures[lib], artifact, expected_code=1)
    assert b"private.txt" not in artifact.read_bytes()
    bundle = Path(__file__).resolve().parents[1] / "sdk/bundle.py"
    dest = root / "extracted"
    broken = root / "damaged.vimp"
    original = artifact.read_bytes()
    for data in (original[:-1], original.replace(b"content", b"changed"),
                 original.replace(b"main.lua", b"../a.lua"), bytes(64) + original[64:]):
        broken.write_bytes(data)
        proc = subprocess.run([sys.executable, bundle, broken, public, dest, "--tool", tool],
                              timeout=10, capture_output=True)
        assert proc.returncode and not dest.exists()
    subprocess.run([sys.executable, bundle, artifact, public, dest, "--tool", tool], timeout=10, check=True)
    for side in ("check", "check-client"):
        assert "lib@1.0.0" in run(tool, side, dest)
    first = root / "first"
    wrong = root / "wrong"
    wrong.write_bytes(secrets.token_bytes(32))
    run(tool, "install", "-", lib, first, wrong, signatures[lib], success=False)
    run(tool, "install", "-", lib, first, success=False)
    for name in ("main.lua", "client.lua", "data.txt", "resource.json"):
        path = lib / name
        original = path.read_bytes()
        path.write_bytes(original + b" ")
        assert "Invalid package signature" in deploy("install", "-", lib, first, success=False)
        path.write_bytes(original)
    assert not first.exists()
    deploy("install", "-", lib, first)
    assert not (first / "lib/private.txt").exists()
    assert (first / "lib/data.txt").read_text() == "content"
    assert "lib" in run(tool, "check", first)
    run(tool, "check-client", first)
    deploy("install", "-", lib, first, success=False)
    deploy("install", first, lib, root / "duplicate", success=False)
    app = root / "app"
    write(app, "1.0.0", ["lib@^1.0.0"], "ready=true")
    deploy("install", "-", app, root / "missing", success=False)
    assert not (root / "missing").exists()
    second = root / "second"
    deploy("install", first, app, second)
    assert "app" in run(tool, "check", second)
    third = root / "third"
    deploy("update", second, lib, third, success=False)
    write(lib, "2.0.0", [], "error('incompatible')")
    deploy("update", second, lib, third, success=False)
    assert not third.exists()
    write(lib, "1.2.0", [], "console.info('updated')")
    original = (lib / "data.txt").read_bytes()
    (lib / "data.txt").write_bytes(b"changed")
    assert "Invalid package signature" in deploy("update", second, lib, third, success=False)
    (lib / "data.txt").write_bytes(original)
    assert not third.exists()
    deploy("update", second, lib, third)
    report = json.loads(run(tool, "profile", third))
    app_info = next(entry for entry in report["resources"] if entry["name"] == "app")
    assert app_info["dependencies"] == ["lib"] and app_info["active"]
    assert app_info["version"] == "1.0.0" and not app_info["failure"]
    assert "lib@1.2.0" in run(tool, "check", third)
    assert "lib@1.0.0" in run(tool, "check", second)
    assert json.loads((third / "lib/resource.json").read_text())["version"] == "1.2.0"
    assert (third / "app/resource.json").read_bytes() == (second / "app/resource.json").read_bytes()
    fourth = root / "fourth"
    deploy("uninstall", third, "lib", fourth, success=False)
    deploy("uninstall", third, "unknown", fourth, success=False)
    assert not fourth.exists()
    deploy("uninstall", third, "app", fourth)
    assert not (fourth / "app").exists()
    assert (third / "app/data.txt").is_file()
    assert "lib@1.2.0" in run(tool, "check", fourth)
    empty = root / "empty"
    deploy("uninstall", fourth, "lib", empty)
    assert not list(empty.iterdir())
    (app / "client.lua").write_text("function invalid(")
    deploy("install", first, app, root / "broken", success=False)
    assert not (root / "broken").exists()
    assert not (first / "app").exists()
# ROCLIC
