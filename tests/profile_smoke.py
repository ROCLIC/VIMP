# ROCLIC
"""Round-trip reference data across independent dedicated server processes."""
import json
from pathlib import Path
import shutil


def check_profiles(folder, run):
    root = folder / "profiles"
    resource = root / "accounts"
    resource.mkdir(parents=True)
    source = Path(__file__).resolve().parents[1] / "examples/persistence/profiles.lua"
    shutil.copyfile(source, resource / source.name)
    (resource / "resource.json").write_text(json.dumps({
        "name": "accounts", "sharedScript": source.name, "script": "main.lua",
        "serverPermissions": ["storage"]
    }), encoding="utf-8")
    cases = [
        ('user', 7, '"María", 1700000000'),
        ('user', 8, '"Jo\\0sé", 1700000001'),
    ]
    # ROCLIC
    for phase in ("save", "load"):
        checks = []
        for kind, identifier, fields in cases:
            args = f'"{kind}", {identifier}'
            call = f"{args}, {fields}" if phase == "save" else args
            checks.append(f"""
                if index == {len(checks) + 1} then
                    expected = records.pack({fields})
                    kind, identifier = {args}
                    pending = profiles.{phase}({call})
                    return
                end""")
        script = r"""
local pending, index, expected, kind, identifier
local function advance()
    index = index + 1
""" + "\n".join(checks) + r"""
    console.info("records passed")
end
function on_start()
    index = 0
    if records.unpack("2s\1x") or records.unpack("1s\4xx") or records.pack(false)
        or records.pack(1.5) or profiles.load("user", -1)
        or profiles.save("user", 3, 123, 0)
        or profiles.decode("user", 1, records.pack("user", 2, "A", 1))
        or profiles.decode("user", 1, records.pack("user", 1, "A", -1)) then
        return
    end
    advance()
end
function on_storage_result(id, status, value)
    if pending ~= id then return end
""" + ('    if status == "stored" then advance() end' if phase == "save" else
       '    if status == "ok" and records.pack(profiles.decode(kind, identifier, value)) '
       '== expected then advance() end') + "\nend\n"
        (resource / "main.lua").write_text(script, encoding="utf-8")
        run(["[RESOURCE:accounts] records passed"], root)
    print(f"Recovered {len(cases)} records across dedicated server restarts")
# ROCLIC
