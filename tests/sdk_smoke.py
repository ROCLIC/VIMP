# ROCLIC
import argparse
import json
import pathlib
import subprocess
import tempfile


def invoke(tool, *args, success=True, expected_code=None):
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
    return result


def run(tool, *args, success=True, expected_code=None):
    result = invoke(tool, *args, success=success, expected_code=expected_code)
    return result.stdout + result.stderr


# ROCLIC
def read_profile(tool, command, root, *options, ticks, expected_code=0):
    result = invoke(tool, command, root, *options, expected_code=expected_code)
    report = json.loads(result.stdout)
    assert report["ticks"] == ticks, report
    resources = {resource["name"]: resource for resource in report["resources"]}
    assert len(resources) == len(report["resources"]), report
    for resource in resources.values():
        assert type(resource["active"]) is bool, resource
        for field in ("ticks", "tick_wall_ns", "max_tick_wall_ns", "lua_heap_bytes", "lua_peak_heap_bytes"):
            assert type(resource[field]) is int and resource[field] >= 0, (field, resource)
        assert 1 <= resource["ticks"] <= ticks, resource
        assert 0 <= resource["max_tick_wall_ns"] <= resource["tick_wall_ns"], resource
        assert resource["tick_wall_ns"] > 0, resource
        assert resource["lua_peak_heap_bytes"] > 0, resource
        assert resource["lua_peak_heap_bytes"] >= resource["lua_heap_bytes"], resource
    return resources, report["failures"]


def verify_runtime_profiles(tool, root):
    for command, options, ticks in (
        ("profile", (), 10),
        ("profile-client", ("--ticks", "7"), 7),
    ):
        resources, failures = read_profile(tool, command, root, *options, ticks=ticks)
        assert not failures and set(resources) == {"orbit"}, (resources, failures)
        assert resources["orbit"]["active"] and resources["orbit"]["lua_heap_bytes"] > 0, resources
    for command, ticks in (("profile", "0"), ("profile-client", "301")):
        result = invoke(tool, command, root, "--ticks", ticks, expected_code=1)
        assert "[FATAL]" in result.stderr, result


def verify_watchdog_profile(tool, root):
    run(tool, "init", root, "watchdog")
    (root / "watchdog" / "main.lua").write_text(
        "function on_tick() while true do end end\n", encoding="utf-8"
    )
    resources, failures = read_profile(
        tool, "profile", root, "--ticks", "12", ticks=12, expected_code=1
    )
    assert set(resources) == {"orbit", "watchdog"}, resources
    assert len(failures) == 1 and failures[0]["name"] == "watchdog", failures
    assert "execution budget" in failures[0]["reason"], failures
    stopped = resources["watchdog"]
    healthy = resources["orbit"]
    assert not stopped["active"] and stopped["ticks"] == 1, stopped
    assert stopped["lua_heap_bytes"] == 0 and stopped["lua_peak_heap_bytes"] > 0, stopped
    assert healthy["active"] and healthy["lua_heap_bytes"] > 0, healthy
    assert healthy["ticks"] > stopped["ticks"], (stopped, healthy)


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


def verify_migration(tool, root):
    destination = root.parent / "converted"
    for name, side, api in (("clock", "server", "Citizen."), ("notice", "client", "")):
        src = root / name
        src.mkdir()
        manifest = src / "fxmanifest.lua"
        manifest.write_text(f"{side}_script 'entry.lua'\n", encoding="utf-8")
        code = f"""
            local complete = 0
            {api}CreateThread(function() {api}Wait(40) complete = complete + 1 end)
            {api}SetTimeout(60, function() complete = complete + 1 end)
            function on_tick()
                if timers.now() > 0.2 and complete ~= 2 then failed() end
            end
        """
        (src / "entry.lua").write_text(code, encoding="utf-8")
        before = {p.name: p.read_bytes() for p in src.iterdir()}
        assert "outside" in run(tool, "migrate", manifest, src / "nested", expected_code=1)
        assert "[MIGRATE] Created" in run(tool, "migrate", manifest, destination)
        result = destination / name
        snapshot = {p.name: p.read_bytes() for p in result.iterdir()}
        assert snapshot[f"{side}.lua"] == before["entry.lua"]
        assert "already exists" in run(tool, "migrate", manifest, destination, expected_code=1)
        assert snapshot == {p.name: p.read_bytes() for p in result.iterdir()}
        assert before == {p.name: p.read_bytes() for p in src.iterdir()}
    for operation, expected in (("check", "clock"), ("check-client", "notice")):
        assert run(tool, operation, destination).strip() == f"[RESOURCE] Passed {expected}"
    invalid = root / "dynamic"
    invalid.mkdir()
    path = invalid / "fxmanifest.lua"
    path.write_text("server_script(generate_path())", encoding="utf-8")
    assert "scan stopped" in run(tool, "migrate", path, destination, expected_code=2)
    assert not (destination / "dynamic").exists()


def verify_manifest_diagnostics(tool, root):
    src = root / "diagnostics"
    src.mkdir()
    manifest = src / "fxmanifest.lua"
    (src / "main.lua").write_text("missing()", encoding="utf-8")
    destination = root.parent / "invalid-output"
    for expression, message in (
        ("unmapped 'test'", "unmapped: directive has no manifest mapping"),
        ("client_scripts {}", "client_scripts: empty declaration"),
        ("client_script(dynamic())", "scan stopped"),
        ("client_script 'missing", "unterminated string"),
        ("--[==[ unterminated", "unterminated block comment"),
        ("dependency '../escape'", "expected a unique"),
    ):
        manifest.write_bytes(("server_script 'main.lua'\r\n-- ignored\r" + expression).encode())
        for operation, args in (("audit", []), ("migrate", [destination])):
            output = run(tool, operation, manifest, *args, expected_code=2)
            assert "[REVIEW] line 3 " in output and message in output, output
            assert not destination.exists()


def verify_native_manifest(tool, root):
    group = root.parent / "native"
    src = group / "sample"
    src.mkdir(parents=True)
    path = src / "resource.json"
    (src / "main.lua").write_text("function on_tick() end", encoding="utf-8")
    valid = {"name": "sample", "script": "main.lua", "clientScript": "main.lua"}
    for mode in ("check", "check-client"):
        path.write_text(json.dumps(valid), encoding="utf-8")
        assert "Passed sample" in run(tool, mode, group)
        for bad in (
            "[]", '{"name":"sample"}', '{"name":"sample","name":"sample","script":"main.lua"}',
            json.dumps({**valid, "name": "another"}),
            json.dumps({**valid, "dependencies": ["missing", "missing"]}),
            json.dumps({**valid, "dependencies": ["a"] * 8}),
            json.dumps({**valid, "dependencies": "test"}),
            json.dumps({**valid, "unknown": 1}),
            json.dumps({**valid, "sharedScript": "../escape.lua"}),
            json.dumps({**valid, "script": False}),
            json.dumps(valid) + " " * 4096,
        ):
            path.write_text(bad, encoding="utf-8")
            assert "[FATAL]" in run(tool, mode, group, expected_code=1)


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
        verify_runtime_profiles(args.tool, root)
        client.write_text("function on_tick() while true do end end\n", encoding="utf-8")
        assert "execution budget" in run(args.tool, "check-client", root, success=False)
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check", root)
        script.write_text("function on_tick() error('stopped') end\n", encoding="utf-8")
        assert "[RESOURCE] orbit" in run(args.tool, "check", root, success=False)
        script.write_text(source, encoding="utf-8")
        verify_watchdog_profile(args.tool, root)
        verify_manifest_audit(args.tool, root)
        verify_migration(args.tool, root)
        verify_manifest_diagnostics(args.tool, root)
        verify_native_manifest(args.tool, root)
    print("SDK scaffold, runtime checks, Lua profiling and static manifest audit passed")


if __name__ == "__main__":
    main()
# ROCLIC
