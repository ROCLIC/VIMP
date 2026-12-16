# ROCLIC
import json


def verify_packages(run, tool, parent):
    root = parent / "packages"
    lib = root / "lib"
    lib.mkdir(parents=True)

    def write(folder, version, dependencies, code):
        folder.mkdir(exist_ok=True)
        manifest = dict(name=folder.name, version=version, dependencies=dependencies,
                        script="main.lua", clientScript="client.lua", files=["data.txt"])
        (folder / "resource.json").write_text(json.dumps(manifest))
        (folder / "main.lua").write_text(code)
        (folder / "client.lua").write_text("ready=true")
        (folder / "data.txt").write_text("content")

    # ROCLIC
    write(lib, "1.0.0", [], "console.info('installed')")
    (lib / "private.txt").write_text("excluded")
    first = root / "first"
    run(tool, "install", "-", lib, first)
    assert not (first / "lib/private.txt").exists()
    assert (first / "lib/data.txt").read_text() == "content"
    assert "lib" in run(tool, "check", first)
    run(tool, "check-client", first)
    run(tool, "install", "-", lib, first, success=False)
    run(tool, "install", first, lib, root / "duplicate", success=False)
    app = root / "app"
    write(app, "1.0.0", ["lib@^1.0.0"], "ready=true")
    run(tool, "install", "-", app, root / "missing", success=False)
    assert not (root / "missing").exists()
    second = root / "second"
    run(tool, "install", first, app, second)
    assert "app" in run(tool, "check", second)
    third = root / "third"
    run(tool, "update", second, lib, third, success=False)
    write(lib, "2.0.0", [], "error('incompatible')")
    run(tool, "update", second, lib, third, success=False)
    assert not third.exists()
    write(lib, "1.2.0", [], "console.info('updated')")
    run(tool, "update", second, lib, third)
    assert "lib@1.2.0" in run(tool, "check", third)
    assert "lib@1.0.0" in run(tool, "check", second)
    assert json.loads((third / "lib/resource.json").read_text())["version"] == "1.2.0"
    assert (third / "app/resource.json").read_bytes() == (second / "app/resource.json").read_bytes()
    fourth = root / "fourth"
    run(tool, "uninstall", third, "lib", fourth, success=False)
    run(tool, "uninstall", third, "unknown", fourth, success=False)
    assert not fourth.exists()
    run(tool, "uninstall", third, "app", fourth)
    assert not (fourth / "app").exists()
    assert (third / "app/data.txt").is_file()
    assert "lib@1.2.0" in run(tool, "check", fourth)
    empty = root / "empty"
    run(tool, "uninstall", fourth, "lib", empty)
    assert not list(empty.iterdir())
    (app / "client.lua").write_text("function invalid(")
    run(tool, "install", first, app, root / "broken", success=False)
    assert not (root / "broken").exists()
    assert not (first / "app").exists()
# ROCLIC
