# ROCLIC
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    args = parser.parse_args()
    repo = Path(__file__).resolve().parents[1]
    generate = [sys.executable, repo / "scripts/lua_reference.py", "--tool", args.tool]
    subprocess.run([*generate, "--check"], check=True)
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        command = [*generate, "--output", folder]
        subprocess.run(command, check=True)
        docs = folder / "docs/LUA_API.md"
        reference = docs.read_text(encoding="utf8")
        types = (folder / "sdk/types/vimp.lua").read_text(encoding="utf8")
        editor = (folder / "sdk/editor/api.js").read_text(encoding="utf8")
        api = json.loads(editor.split("const vimpAPI = ", 1)[1].rsplit(";", 1)[0])
        version = subprocess.check_output([args.tool, "--version"], text=True).strip()
        assert version in types and version in reference
        assert len(re.findall("^function ", types, flags=re.MULTILINE)) == len(api) >= 60
        for item in api:
            assert "function " + item["call"] + " end" in types
            assert item["example"] in reference and item["description"] in reference
            assert item["returns"] in reference and all(p in reference for p in item["params"])
        # ROCLIC
        root = folder / "examples"
        subprocess.run([args.tool, "init", root, "contract", "paired"], check=True)
        server = root / "contract/main.lua"
        client = root / "contract/client.lua"
        declared = next(item["example"] for item in api if item["name"] == "exports.declare")
        server.write_text(declared + '\nif on_export("consumer", "score", 0) ~= 1 then error("score") end\n', encoding="utf8")
        subprocess.run([args.tool, "check", root], check=True)
        server.write_text("if false then\n" + types + "\nend\n", encoding="utf8")
        subprocess.run([args.tool, "check", root], check=True)
        samples = re.findall(r"```lua\n(.+?)\n```", reference, re.DOTALL)
        assert len(samples) == len(api) + 3
        checks = ["if false then"] + samples + ["end", "function on_start()",
            "local handle = world.spawn_object(0, 0, 1)",
            samples[-3], "if failure or value ~= 'VIMP' then error('runtime') end",
            samples[-2], "if failure or value ~= 5 then error('distance') end",
            samples[-1], "if failure or value ~= true then error('owner') end", "end"]
        server.write_text("\n".join(checks), encoding="utf8")
        client.write_text(samples[-1].replace("handle", "1") +
                          "\nif failure ~= 'wrong_context' then error('context') end")
        for mode in ("check", "check-client"):
            subprocess.run([args.tool, mode, root], check=True)
        for path, mode, count, extra in [
                ("resources", "check", 1, []), ("roleplay/resources", "check", 18, ["--entry", "rp"]),
                ("scenarios/harbor/resources", "check", 2, []),
                ("scenarios/harbor/resources", "check-client", 1, []),
                ("nui", "check-client", 1, [])]:
            output = subprocess.check_output([args.tool, mode, repo / "examples" / path, *extra], text=True)
            assert output.count("[RESOURCE] Passed ") == count, output
        docs.write_text(reference.replace("world.exists", "world.unknown"), encoding="utf8")
        invalid = subprocess.run([*command, "--check"], capture_output=True)
        assert invalid.returncode and b"Outdated docs/LUA_API.md" in invalid.stderr


if __name__ == "__main__":
    main()
# ROCLIC
