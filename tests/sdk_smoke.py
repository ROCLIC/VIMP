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
    assert schema["required"] == ["name", "script"]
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
        script.write_text("function on_tick() error('stopped') end\n", encoding="utf-8")
        assert "[RESOURCE] orbit" in run(args.tool, "check", root, success=False)
    print("SDK scaffold, existing-resource protection and runtime validation passed")


if __name__ == "__main__":
    main()
# ROCLIC
