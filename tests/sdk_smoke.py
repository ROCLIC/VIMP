# ROCLIC
import argparse
import json
import pathlib
import subprocess
import tempfile


def run(tool, *args, success=True, expected_code=None):
    result = subprocess.run(
        [tool, *args], capture_output=True, encoding="utf-8", errors="replace",
        timeout=5, check=False,
    )
    if expected_code is None:
        matched = (result.returncode == 0) == success
    else:
        matched = result.returncode == expected_code
    if not matched:
        raise AssertionError((args, result.returncode, result.stdout, result.stderr))
    return result.stdout + result.stderr


# ROCLIC
def verify_manifest_audit(tool, root):
    resource = root / "migration"
    dependency = root / "provided"
    resource.mkdir()
    dependency.mkdir()
    (dependency / "resource.json").write_text('{"name":"provided","script":"main.lua"}', encoding="utf-8")
    (dependency / "main.lua").write_text("-- present", encoding="utf-8")
    for name in ("server.lua", "client.lua", "shared.lua"):
        (resource / name).write_text("This is deliberately invalid Lua.", encoding="utf-8")
    manifest = resource / "fxmanifest.lua"
    literal = (
        "--[=[ server_script 'ignored.lua' ]=]\n"
        "fx_version 'cerulean'\n"
        "server_scripts({'server.lua';})\n"
        'client_script("client.lua"); shared_script "shared.lua"\n'
        "dependencies { 'provided' }\n"
    )
    manifest.write_text(literal, encoding="utf-8-sig")
    before = {file.name: file.read_bytes() for file in resource.iterdir()}
    output = run(tool, "audit", manifest, expected_code=0)
    for line in (
        "[MAP] name = migration", "[MAP] script = server.lua", "[MAP] clientScript = client.lua",
        "[MAP] sharedScript = shared.lua", "[MAP] dependencies += provided", "literal manifest candidate",
    ):
        assert line in output, output
    assert "ignored.lua" not in output and "[REVIEW]" not in output, output
    assert {file.name: file.read_bytes() for file in resource.iterdir()} == before

    manifest.write_text(
        literal
        + "server_scripts { '../outside.lua', 'wildcard*.lua', 'absent.lua' }\n"
        + "file 'ui.html'\nui_page 'ui.html'\nserver_export 'build'\n"
        + "dependencies { 'missing', 'provided', '/server:123' }\n"
        + "local dynamic_entry = 'server.lua'\n",
        encoding="utf-8",
    )
    output = run(tool, "audit", manifest, expected_code=2)
    for line in (
        "combine multiple files", "without directories or globs", "absent.lua: script is missing",
        "asset packaging", "interface loading", "adapt exports", "missing: sibling dependency",
        "unique, valid sibling", "scan stopped", "manual review required",
    ):
        assert line in output, output

    manifest.write_bytes(b" " * 32769)
    assert "1..32768 bytes" in run(tool, "audit", manifest, expected_code=1)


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
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check", root, "--world-capacity", "1024")
        assert "1 to 1024" in run(args.tool, "check", root, "--world-capacity", "1025", success=False)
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
        verify_manifest_audit(args.tool, root)
    print("SDK scaffold, runtime checks on both sides and static manifest audit passed")


if __name__ == "__main__":
    main()
# ROCLIC
