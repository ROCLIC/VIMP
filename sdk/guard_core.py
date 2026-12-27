# ROCLIC
"""ScriptGuard v1. Only ciphertext and signed authorizations cross trust boundaries."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import time

from cryptography.hazmat.primitives import hashes, serialization as der
from cryptography.hazmat.primitives.asymmetric import ed25519, padding, rsa
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

import bundle
import repository as repo
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "services"))
from private_file import create_private

PACKAGE = b"VIMP-SG-P1\n"
LEASE = b"VIMP-SG-L1\n"
REQUEST = b"VIMP-SG-R1\n"
DENIAL = b"VIMP-SG-D1\n"
LIMIT = 6 * 1024 * 1024
OAEP = padding.OAEP(padding.MGF1(hashes.SHA256()), hashes.SHA256(), None)
PSS = padding.PSS(padding.MGF1(hashes.SHA256()), 32)


def require(condition, message="Invalid ScriptGuard data"):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def now():
    return int(time.time())


def read(path, maximum=8192):
    require(path.is_file() and not path.is_symlink() and path.stat().st_nlink == 1)
    with path.open("rb") as stream:
        data = stream.read(maximum + 1)
    require(0 < len(data) <= maximum)
    return data


def save(path, data, replace=False):
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    require(not path.parent.is_symlink())
    pending = path.with_name(".pending-" + secrets.token_hex(16)) if replace else path
    with os.fdopen(create_private(pending), "wb") as stream:
        stream.write(data)
        stream.flush()
        os.fsync(stream.fileno())
    if replace:
        os.replace(pending, path)


def new_key(home, role):
    require(role in ("issuer", "author", "identity", "vault"))
    signing = role in ("issuer", "author")
    key = ed25519.Ed25519PrivateKey.generate() if signing else rsa.generate_private_key(65537, 3072)
    save(home / (role + ".der"), key.private_bytes(
        der.Encoding.DER, der.PrivateFormat.PKCS8, der.NoEncryption()))
    public = key.public_key().public_bytes_raw() if signing else rsa_public(key)
    save(home / (role + ".pub"), public)
    return digest(public)


def rsa_public(key):
    return key.public_key().public_bytes(der.Encoding.DER, der.PublicFormat.SubjectPublicKeyInfo)


def secret(home, role):
    path = home / (role + ".der")
    require(os.name == "nt" or not path.stat().st_mode & 0o077, "Unsafe key permissions")
    return der.load_der_private_key(read(path), None)


def rsa_key(public):
    key = der.load_der_public_key(public)
    require(isinstance(key, rsa.RSAPublicKey) and key.key_size == 3072 and
            key.public_numbers().e == 65537 and public == key.public_bytes(
                der.Encoding.DER, der.PublicFormat.SubjectPublicKeyInfo))
    return key


def signed(key, prefix, fields):
    data = prefix + repo.encode(fields)
    return key.sign(data) + data


def verified(public, prefix, data):
    require(data[64:].startswith(prefix))
    ed25519.Ed25519PublicKey.from_public_bytes(public).verify(data[:64], data[64:])
    raw = data[64 + len(prefix):]
    fields = json.loads(raw)
    require(isinstance(fields, dict) and repo.encode(fields) == raw)
    return fields


def product(name, version, side):
    require(bundle.NAME.fullmatch(name) and bundle.safe(name) and
            re.fullmatch(repo.VERSION, version) and side in ("server", "client"))
    return f"{name}\n{version}\n{side}".encode()


# ROCLIC
def protect(home, source, tool, vault, side, output):
    subprocess.run([str(tool.resolve()), "guard-lint", str(source)], check=True)
    manifest = read(source / "resource.json", 4096)
    info = repo.decode(manifest)
    name, version = info["name"], info["version"]
    aad = product(name, version, side)
    target = "script" if side == "server" else "clientScript"
    scripts = [info[k] for k in ("script", "clientScript", "sharedScript") if k in info]
    require(len(set(s.lower() for s in scripts)) == len(scripts), "Use separate scripts")
    names = [info[target], *info.get("files", [])]
    if "sharedScript" in info:
        names.append(info["sharedScript"])
    files = {}
    for item in names:
        path = source / item
        require(bundle.safe(item) and path.resolve().is_relative_to(source.resolve()))
        files[item] = read(path, 256 * 1024).hex()
    data = repo.encode(dict(manifest=manifest.decode(), files=files))
    key = AESGCM.generate_key(256)
    nonce = os.urandom(12)
    package = signed(secret(home, "author"), PACKAGE, dict(
        name=name, version=version, side=side, nonce=nonce.hex(),
        cipher=AESGCM(key).encrypt(nonce, data, aad).hex(),
        sealed=rsa_key(read(vault)).encrypt(key, OAEP).hex()))
    require(len(package) <= LIMIT)
    save(output, package)
    return digest(package)


def unpack(fields, key):
    aad = product(fields["name"], fields["version"], fields["side"])
    require(len(key) == 32)
    plain = AESGCM(key).decrypt(bytes.fromhex(fields["nonce"]), bytes.fromhex(fields["cipher"]), aad)
    content = json.loads(plain)
    manifest = repo.decode(content["manifest"].encode())
    require((manifest["name"], manifest["version"]) == (fields["name"], fields["version"]))
    return content


def request(home, license_id, name, version, side):
    product(name, version, side)
    key = secret(home, "identity")
    data = dict(license=license_id, name=name, version=version, side=side,
                public=rsa_public(key).hex(), nonce=secrets.token_hex(16), time=now())
    data["proof"] = key.sign(REQUEST + repo.encode(data), PSS, hashes.SHA256()).hex()
    return data


def split(data):
    size = int.from_bytes(data[:4], "big")
    require(64 < size <= 8192 and 0 < len(data) - size - 4 <= LIMIT)
    return data[4:4 + size], data[4 + size:]


def author_pin(home, name):
    product(name, "0.0.0", "server")
    pin = home / "authors" / (name + ".pub")
    return read(pin if pin.exists() or pin.is_symlink() else home / "author.pub")


def validate(home, data, expected=None):
    lease, package = split(data)
    grant = verified(read(home / "issuer.pub"), LEASE, lease)
    fields = verified(author_pin(home, grant["name"]), PACKAGE, package)
    key = secret(home, "identity")
    require(grant["identity"] == digest(rsa_public(key)) and grant["hash"] == digest(package))
    for field in ("name", "version", "side"):
        require(grant[field] == fields[field])
    if expected:
        for field in ("license", "nonce", "name", "version", "side"):
            require(grant[field] == expected[field], "Mismatched activation")
    require(grant["issued"] <= now() < grant["until"] <= grant["issued"] + 604800,
            "Authorization expired or premature")
    unpack(fields, key.decrypt(bytes.fromhex(grant["wrapped"]), OAEP))
    return grant
# ROCLIC
