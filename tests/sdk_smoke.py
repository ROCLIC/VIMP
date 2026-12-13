# ROCLIC
import argparse
import json
import pathlib
import subprocess
import tempfile


def run(tool, *args, success=True):
    result = subprocess.run(
        [tool, *args], capture_output=True, encoding="utf-8", errors="replace",
        timeout=5, check=False,
    )
    if (result.returncode == 0) != success:
        raise AssertionError((args, result.returncode, result.stdout, result.stderr))
    return result.stdout + result.stderr


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=pathlib.Path, required=True)
    parser.add_argument("--schema", type=pathlib.Path, required=True)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()
    schema = json.loads(args.schema.read_text(encoding="utf-8"))
    assert schema["required"] == ["name"]
    assert {tuple(option["required"]) for option in schema["anyOf"]} == {("script",), ("clientScript",)}
    assert run(args.tool, "--version").strip() == f"VIMP {args.version} Alpha"
    with tempfile.TemporaryDirectory(prefix="vimp-sdk-") as directory:
        root = pathlib.Path(directory) / "resources"
        run(args.tool, "init", root, "Orbit", success=False)
        assert not root.exists()
        run(args.tool, "init", root, "orbit")
        script = root / "orbit" / "main.lua"
        source = script.read_text(encoding="utf-8")
        assert source.count("-- ROCLIC") == 3
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check", root)
        assert "already exists" in run(args.tool, "init", root, "orbit", success=False)
        assert script.read_text(encoding="utf-8") == source
        manifest = script.parent / "resource.json"
        definition = json.loads(manifest.read_text(encoding="utf-8"))
        definition["clientScript"] = "client.lua"
        manifest.write_text(json.dumps(definition), encoding="utf-8")
        client = script.parent / "client.lua"
        client.write_text(
            "function on_start() if world ~= nil then error('server API') end end\n",
            encoding="utf-8",
        )
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check-client", root)
        client.write_text("function on_tick() while true do end end\n", encoding="utf-8")
        assert "execution budget" in run(args.tool, "check-client", root, success=False)
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check", root)
        script.write_text("function on_tick() error('stopped') end\n", encoding="utf-8")
        assert "[RESOURCE] orbit" in run(args.tool, "check", root, success=False)
    print("SDK scaffold, resource protection and runtime checks on both sides passed")


if __name__ == "__main__":
    main()
# ROCLIC
