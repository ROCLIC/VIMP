# ROCLIC
"""Exercise real panel commands and the supervised process pipe on both platforms."""
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import socket
import sys
import tempfile
from time import perf_counter_ns
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "services"))
from directory_smoke import until
from directory_store import DirectoryConflict
from managed_server import ManagedServer


def write_harbor(assets):
    resource = assets / "harbor"
    resource.mkdir(parents=True)
    (resource / "resource.json").write_text(json.dumps({"name": "harbor", "script": "main.lua"}))
    (resource / "main.lua").write_text("""
function on_start() commands.listen("echo") console.info("harbor ready") end
-- A burst may exceed the resource log quota. Preserve every command in dispatch order.
local pending, head, tail = {}, 1, 0
function on_command(name, value)
    if name == "echo" then
        tail = tail + 1
        pending[tail] = value
    end
end
function on_tick()
    while head <= tail and console.info("received " .. pending[head]) do
        pending[head] = nil
        head = head + 1
    end
end
""")


def lines(server, prefix):
    marker = "[RESOURCE:harbor] " + prefix
    return [line.partition(marker)[2] for line in server.snapshot()["logs"] if marker in line]


def echo(server, generation, argument):
    return server.control(generation, action="command", name="harbor:echo", argument=argument)


def check_output(server, expected):
    until(lambda: len(lines(server, "received ")) >= len(expected))
    assert lines(server, "received ") == expected, server.snapshot()["logs"]


def lifecycle(server, generation):
    for action in ("stop", "start", "restart"):
        server.control(generation, action=action, resource="harbor")
        item, = server.snapshot()["resources"]
        assert item["active"] == (action != "stop") and not item["failed"]
    assert echo(server, generation, "hello") == 4
    check_output(server, ["hello"])
    assert len(lines(server, "harbor ready")) == 3


# ROCLIC
def contention(server, generation):
    server.control(generation, action="restart", resource="harbor")
    request = Path(server.directory.name) / "request.json"
    replace = Path.replace
    conflicts = []

    # Keep a real reader open through the first atomic replacement. POSIX
    # allows that replacement. Windows must retry the same staged message.
    with request.open("rb") as reader:
        def observed_replace(source, target):
            try:
                return replace(source, target)
            except PermissionError as error:
                conflicts.append(error.winerror)
                reader.close()
                raise
        with patch.object(Path, "replace", observed_replace):
            assert echo(server, generation, "first") == 2
        if os.name == "nt":
            assert conflicts and conflicts[0] in (5, 32, 33)
        else:
            assert not conflicts
    assert echo(server, generation, "second") == 3
    check_output(server, ["first", "second"])


def concurrent(server, generation):
    def send(index):
        argument = f"message-{index}"
        start = perf_counter_ns()
        sequence = echo(server, generation, argument)
        return sequence, argument, perf_counter_ns() - start
    with ThreadPoolExecutor(max_workers=4) as workers:
        received = sorted(workers.map(send, range(12)))
    assert [seq for seq, _, _ in received] == list(range(1, 13))
    check_output(server, [argument for _, argument, _ in received])
    print(json.dumps({"commands": len(received), "workers": 4,
                      "control_ns": [elapsed for _, _, elapsed in received]}))


def rejection(server, generation):
    def reject(expected, **kwargs):
        try:
            server.control(generation, action="command", **kwargs)
        except DirectoryConflict as error:
            assert str(error) == expected
        else:
            raise AssertionError("Unexpected command acceptance")

    server.control(generation, action="stop", resource="harbor")
    reject("Action rejected", name="harbor:echo", argument="stopped")
    server.control(generation, action="start", resource="harbor")
    reject("Action rejected", name="harbor:unknown", argument="invalid")
    assert echo(server, generation, "recovered") == 5
    check_output(server, ["recovered"])


def main(binary, scenario):
    with tempfile.TemporaryDirectory(prefix="vimp-panel-command-") as tmp:
        root = Path(tmp)
        config = root / "server.json"
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.bind(("127.0.0.1", 0))
            config.write_text(json.dumps({"host": "127.0.0.1", "port": sock.getsockname()[1]}))
        write_harbor(root / "resources")
        with ManagedServer(binary, config, root / "resources") as server:
            server.action("start")
            until(lambda: server.snapshot()["state"] == "running")
            before = server.snapshot()
            scenario(server, before["generation"])
            after = server.snapshot()
            assert after["pid"] == before["pid"] and after["state"] == "running"


if __name__ == "__main__":
    cases = {case.__name__: case for case in (lifecycle, contention, concurrent, rejection)}
    main(Path(sys.argv[1]), cases[sys.argv[2]])
# ROCLIC
