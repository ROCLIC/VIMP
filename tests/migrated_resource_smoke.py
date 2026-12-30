# ROCLIC
"""Run a converted Lua resource through a VIMP dedicated server and client."""
import argparse
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time

SERVER = """
if GetConvarInt("limit", 10) ~= 0 or GetConvarBool("show", true) ~= false
    or GetConvar("label", "none") ~= "pier" or GetConvarInt("fraction", 7) ~= 7 then
    invalid_config()
end
RegisterCommand("check", function(id, args, raw)
    if id == 0 and args[1] == "a" and args[2] == "b" and raw == "check a  b" then
        print("server command")
    end
end, false)
local put = storage.put("cost", 125)
local get
function on_storage_result(id, status, value)
    if id == put and status == "stored" then
        get = storage.get("cost")
    elseif id == get and status == "ok" and value == 125 then
        print("stored and read")
    end
end
GlobalState.price = 7
if GlobalState.price ~= 7 then failed() end
RegisterNetEvent("request", function(value)
    if value == 21 and source ~= "0" and not TriggerServerEvent then
        if not state.subscribe(source, "price") then failed() end
        SetTimeout(200, function() GlobalState.price = 19 end)
        print("received " .. source)
        TriggerClientEvent("response", source, value * 2)
    end
end)
"""

CLIENT = """
if RegisterCommand("private", function() end, true) then failed() end
RegisterCommand("check", function(id, args, raw)
    if id == 0 and args[1] == "view" and args[2] == nil and raw == "check view" then
        print("client command")
    end
end, false)
local ticket
ticket = AddEventHandler("localtest", function(value)
    if value == false and RemoveEventHandler(ticket) and not TriggerClientEvent then
        print("local event")
    end
end)
TriggerEvent("localtest", false)
TriggerEvent("localtest", false)
RegisterNetEvent("response", function(value)
    if value == 42 and source == "0" then print("round trip") end
end)
local previousPrice
local sent = false
function on_tick()
    if GlobalState.price ~= previousPrice then
        previousPrice = GlobalState.price
        GlobalState.price = 100
        if GlobalState.price ~= previousPrice then failed() end
        print("price " .. math.floor(previousPrice))
    end
    if not sent then sent = TriggerServerEvent("request", 21) end
end
"""


def main() -> None:
    if not __debug__:
        raise RuntimeError("Assertions required")
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--reference-bin-dir", type=Path, help="Trusted earlier VIMP distribution")
    args = parser.parse_args()
    ext = ".exe" if os.name == "nt" else ""

    current = args.bin_dir.resolve(strict=True)
    pairs = [(current, current)]
    if args.reference_bin_dir:
        previous = args.reference_bin_dir.resolve(strict=True)
        for name in ("server", "client", "resource"):
            filename = "vimp-" + name + ext
            if (previous / filename).read_bytes() == (current / filename).read_bytes():
                raise ValueError(f"Identical reference binary: {name}")
        pairs = [(current, previous), (previous, current)]
    for host, guest in pairs:
        for restricted in (False, True):
            exercise(host, guest, ext, args.config, restricted)
            print(f"Passed host={'current' if host == current else 'previous'} "
                  f"client={'current' if guest == current else 'previous'} restricted={restricted}")


def exercise(host, guest, ext, configuration, restricted):
    def binary(name):
        return (guest if name == "client" else host) / ("vimp-" + name + ext)

    # ROCLIC
    with tempfile.TemporaryDirectory(prefix="vimp-migration-") as temp:
        root = Path(temp)
        src = root / "pier"
        src.mkdir()
        manifest = src / "fxmanifest.lua"
        manifest.write_text("server_script 'host.lua'\nclient_script 'guest.lua'\n")
        guard = "if world or not RegisterServerEvent or not TriggerClientEvent or TriggerServerEvent then invalid_side() end\n"
        (src / "host.lua").write_text((guard if restricted else "") + SERVER, encoding="utf-8")
        (src / "guest.lua").write_text(CLIENT, encoding="utf-8")
        group = root / "converted"
        subprocess.run([binary("resource"), "migrate", manifest, group], check=True, timeout=5)
        if restricted:
            native = group / "pier" / "resource.json"
            package = json.loads(native.read_text(encoding="utf-8"))
            package["serverPermissions"] = ["network", "storage"]
            native.write_text(json.dumps(package), encoding="utf-8")
        config = json.loads(configuration.read_text(encoding="utf-8"))
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config.update(port=port, host="127.0.0.1", logLevel="info", resourceSettings={
            "pier": {"limit": 0, "show": False, "label": "pier", "fraction": 0.75}})
        path = root / "config.json"
        path.write_text(json.dumps(config))
        log = root / "server.log"
        with log.open("w", encoding="utf-8") as output:
            server = subprocess.Popen([binary("server"), "--config", path, "--resources", group,
                                       "--resource-db", root / "data.sqlite",
                                       "--command", "pier:check", "--command-arg", "a  b",
                                       "--run-for-ms", "3000"], stdout=output, stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic() + 5
                while "Waiting for connections" not in log.read_text(encoding="utf-8"):
                    assert server.poll() is None and time.monotonic() < deadline, log.read_text()
                    time.sleep(0.025)
                client = subprocess.run([binary("client"), "--resources", group, "--port", str(port),
                                         "--command", "pier:check", "--command-arg", "view",
                                         "--run-for-ms", "1500"], capture_output=True, text=True, timeout=6)
                assert client.returncode == 0 and "Disconnected cleanly" in client.stdout, client
                assert client.stdout.count("[RESOURCE:pier] client command") == 1, client.stdout
                assert client.stdout.count("[RESOURCE:pier] price 7") == 1, client.stdout
                assert client.stdout.count("[RESOURCE:pier] price 19") == 1, client.stdout
                assert client.stdout.count("[RESOURCE:pier] local event") == 1, client.stdout
                assert client.stdout.count("[RESOURCE:pier] round trip") == 1, client.stdout
                exit_code = server.wait(timeout=5)
                assert exit_code == 0, (exit_code, log.read_text())
                assert log.read_text().count("[RESOURCE:pier] stored and read") == 1, log.read_text()
                assert log.read_text().count("[RESOURCE:pier] server command") == 1, log.read_text()
                assert log.read_text().count("[RESOURCE:pier] received 1") == 1, log.read_text()
            finally:
                if server.poll() is None:
                    server.kill()
                    server.wait(timeout=3)


if __name__ == "__main__":
    main()
# ROCLIC
