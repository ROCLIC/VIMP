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
        ('character', 101, '7, "Luz", 73, 4'),
        ('character', 102, '7, "Río", 100, 1'),
        ('character', 103, '8, "Sol", 0, 999'),
        ('item', 11, '101, "radio", 1'),
        ('item', 12, '101, "water", 17'),
        ('item', 13, '102, "water", 3'),
        ('vehicle', 41, '101, "VIMP01", 100, 740, 1'),
        ('vehicle', 42, '102, "VIMP02", 25, 999, 0'),
        ('movement', 51, '101, 0, 0, 25000, 25000'),
        ('movement', 52, '101, 51, 25000, -450, 24550'),
        ('movement', 53, '102, 0, 0, 100, 100'),
        ('property', 71, '101, "port_1", 0'),
        ('property', 72, '102, "port_2", 1'),
        ('property', 73, '101, "port_3", 1'),
        ('organization', 81, '"Rescate", 101'),
        ('organization', 82, '"Puerto", 102'),
        ('member', 91, '81, 101, 10'),
        ('member', 92, '81, 103, 1'),
        ('member', 93, '82, 102, 10'),
        ('preferences', 7, '"es", 0, 1'),
        ('preferences', 8, '"en", 85, 0'),
        ('world', 1, '175, 1439, "rain", 1'),
        ('world', 2, '176, 0, "clear", 0'),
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
        or profiles.save("character", 104, 0, "Ada", 10, 2)
        or profiles.save("item", 14, 101, "water", 0)
        or profiles.save("vehicle", 43, 101, "VIMP03", 101, 900, 1)
        or profiles.save("movement", 54, 101, 52, 24550, -500, 25050)
        or profiles.save("property", 74, -1, "port_4", 1)
        or profiles.save("organization", 83, "", 101)
        or profiles.save("member", 94, 82, 101, 11)
        or profiles.save("preferences", 9, "es", 101, 0)
        or profiles.save("world", 3, 177, 1440, "clear", 1)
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
