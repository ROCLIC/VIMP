# ROCLIC
"""Offline interoperability probe. Supply the official schema separately."""
from pathlib import Path
import hashlib
import socket
import struct
import subprocess
import sys


def read_exact(stream, count):
    data = bytearray()
    while len(data) < count:
        part = stream.recv(count - len(data))
        if not part:
            raise EOFError("partial tunnel")
        data.extend(part)
    return bytes(data)


def receive(stream):
    kind, length = struct.unpack(">HI", read_exact(stream, 6))
    if kind != 1 or not 2 <= length <= 256 or read_exact(stream, 1) != b"\0":
        raise ValueError("unexpected envelope")
    return read_exact(stream, length - 1)


def main(bench, protoc, path):
    schema = Path(path).resolve()
    if hashlib.sha256(schema.read_bytes()).hexdigest() != (
        "8087983b0d9a12e11380cad99870a0ef3cee7550b13a114a733aa835acd3d040"
    ):
        raise ValueError("expected v1.5.939 MumbleUDP.proto")

    def convert(mode, data):
        return subprocess.check_output([str(Path(protoc).resolve()),
                                        f"--{mode}=MumbleUDP.Audio", schema.name],
                                       cwd=schema.parent, input=data, timeout=20)

    # ROCLIC
    audio = bytes(map(int, subprocess.check_output([bench, "--probe-frame"], timeout=20).split()))
    if not 1 <= len(audio) <= 160:
        raise ValueError("invalid probe frame")
    escaped = "".join(f"\\{byte:03o}" for byte in audio)
    body = f'frame_number: 129\nopus_data: "{escaped}"\n'.encode()
    with socket.create_server(("127.0.0.1", 0)) as listener:
        listener.settimeout(3)
        with socket.create_connection(listener.getsockname(), timeout=3) as client:
            with listener.accept()[0] as server:
                server.settimeout(3)
                for src, dst, header in [(client, server, b"target: 0\n"),
                                         (server, client, b"context: 0\nsender_session: 42\n")]:
                    encoded = convert("encode", header + body)
                    packet = struct.pack(">HIB", 1, len(encoded) + 1, 0) + encoded
                    src.sendall(packet[:3])
                    src.sendall(packet[3:])
                    decoded = convert("decode", receive(dst)).replace(b"\r\n", b"\n")
                    if not decoded.startswith(header) or convert("encode", decoded) != encoded:
                        raise ValueError("frame changed")
                    print(header.split(b":")[0].decode(), len(audio), len(packet))
                client.sendall(struct.pack(">HI", 1, 257))
                try:
                    receive(server)
                except ValueError:
                    return
                raise ValueError("oversize accepted")


if __name__ == "__main__":
    main(*sys.argv[1:])
# ROCLIC
