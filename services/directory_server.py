# ROCLIC
"""VIMP server directory and enrollment utility."""
import argparse
from contextlib import ExitStack, closing
from getpass import getpass
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import hmac
import ipaddress
import json
import os
import pathlib
import re
import socket
import sqlite3
import ssl
from threading import BoundedSemaphore, Lock
from urllib.parse import urlsplit

from directory_limits import RequestLimits
from directory_query import query_servers
from directory_store import DirectoryConflict, DirectoryStore
from managed_server import ManagedServer
from operator_auth import OperatorAuth
from panel_api import PanelRoutes
from player_auth import PlayerAuth
from game_invite import issue, read_key
from private_file import create_private


def parse_catalog_origin(value):
    """Accept one explicit HTTPS origin. Never reflect the request origin."""
    if not re.fullmatch(r"https://[a-z0-9.-]{1,253}(?::[0-9]{1,5})?/?", value):
        raise ValueError("Expected a single HTTPS origin")
    url = urlsplit(value)
    if not all(re.fullmatch(r"[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?", label)
               for label in url.hostname.split(".")) or url.port == 0:
        raise ValueError("Invalid website host or port")
    port = "" if url.port in (None, 443) else f":{url.port}"
    return f"https://{url.hostname}{port}"


class DirectoryHTTPServer(ThreadingHTTPServer):
    def __init__(self, address, store, tls=None, panel=None, *, catalog_origin=None, game=None):
        self.game = game
        self.catalog_origin = catalog_origin
        self.metrics_lock = Lock()
        self.metrics = dict(responses=0, errors=0, limited=0, saturated=0)
        self.limits = RequestLimits()
        self.store = store
        self.players = PlayerAuth(store)
        self.tls = tls
        self.panel = panel
        self.slots = BoundedSemaphore(24)
        super().__init__(address, Handler)

    def process_request(self, request, address):
        if not self.slots.acquire(blocking=False):
            with self.metrics_lock:
                self.metrics["saturated"] += 1
            self.shutdown_request(request)
            return
        try:
            super().process_request(request, address)
        except BaseException:
            self.slots.release()
            raise

    def process_request_thread(self, request, address):
        try:
            request.settimeout(5)
            if self.tls is not None:
                try:
                    request = self.tls.wrap_socket(request, server_side=True)
                except OSError:
                    self.shutdown_request(request)
                    return
            super().process_request_thread(request, address)
        finally:
            self.slots.release()


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("Duplicate key")
        result[key] = value
    return result


def approved_bindings(store, key, bindings, expected_tag=None):
    if bindings.is_symlink() or not bindings.is_file() or bindings.stat().st_nlink != 1:
        raise ValueError("Expected a regular bindings file without links")
    with bindings.open("rb") as source:
        raw = source.read(262145)
    if len(raw) > 262144:
        raise ValueError("Too many player bindings")
    ids = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=unique_object)
    if (not isinstance(ids, dict) or not 1 <= len(ids) <= 4096 or
            any(type(i) is not int or not 1 <= i <= 2147483647 for i in ids.values()) or
            len(set(ids.values())) != len(ids)):
        raise ValueError("Expected unique positive player bindings")
    with closing(store.connect()) as db:
        for name in ids:
            if not db.execute("SELECT 1 FROM player_accounts WHERE name=?", (name,)).fetchone():
                raise ValueError("Player binding requires an existing account")
    data = (json.dumps(ids, sort_keys=True, separators=(",", ":")) + "\n").encode("ascii")
    tag = hmac.digest(key, b"VIMP-BINDINGS-1\n" + data, "sha256").hex()
    if expected_tag is not None and (not re.fullmatch("[0-9a-f]{64}", expected_tag) or
                                     not hmac.compare_digest(expected_tag, tag)):
        raise ValueError("Bindings do not match the approved server and account mapping")
    return ids, data, tag


def copy_bindings(store, key_path, source, destination, expected_tag):
    _, data, tag = approved_bindings(store, read_key(key_path), source, expected_tag)
    with os.fdopen(create_private(destination), "wb") as output:
        if output.write(data) != len(data):
            raise OSError("Incomplete bindings copy")
        output.flush()
        os.fsync(output.fileno())
    return tag


class AccountInvitations:
    """Explicit local approval for access to existing roleplay accounts on one server."""

    def __init__(self, store, key, status, bindings, *, expected_tag=None):
        self.status = status
        self.key = read_key(key)
        self.ids, _, _ = approved_bindings(store, self.key, bindings, expected_tag)

    def invite(self, account, *, local_port=None):
        if account not in self.ids:
            return None
        ticket = issue(self.key, self.status, account, 30, account_id=self.ids[account],
                       local_port=local_port)
        result = {"name": account, "ticket": ticket}
        if local_port is not None:
            result["port"] = local_port
        return result


class Handler(BaseHTTPRequestHandler):
    server_version = "VIMP"
    sys_version = ""

    def log_message(self, *_):
        pass

    def reply(self, status, data=None, headers=()):
        if getattr(self, "audit_id", None) is not None:
            seq, self.audit_id = self.audit_id, None
            self.server.store.finish_audit(seq, status, getattr(self, "audit_detail", ""))
        body = json.dumps(data, ensure_ascii=True).encode("ascii") if data is not None else b""
        self.send_body(status, body, "application/json", headers)

    def send_body(self, status, body, content_type, headers):
        with self.server.metrics_lock:
            metrics = self.server.metrics
            metrics["responses"] += 1
            metrics["errors"] += int(status >= 400)
            metrics["limited"] += int(status == 429)
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        for name, value in headers:
            self.send_header(name, value)
        self.end_headers()
        if body:
            self.wfile.write(body)

    def read_json(self):
        lengths = self.headers.get_all("Content-Length") or []
        if self.headers.get("Transfer-Encoding") or len(lengths) != 1:
            raise ValueError("Expected a Content-Length")
        size = lengths[0]
        if not size.isascii() or not size.isdecimal() or len(size) > 4 or not 1 <= int(size) <= 1024:
            raise ValueError("Invalid body size")
        if self.headers.get_content_type() != "application/json":
            raise ValueError("Expected JSON")
        body = self.rfile.read(int(size))
        if len(body) != int(size):
            raise ValueError("Truncated body")
        return json.loads(body.decode("utf-8"), object_pairs_hook=unique_object)

    # ROCLIC
    def limited(self, group):
        if self.server.limits.allow(self.client_address[0], group):
            return False
        self.close_connection = True
        self.reply(HTTPStatus.TOO_MANY_REQUESTS, {"error": "rate_limited"}, [("Retry-After", "60")])
        return True

    def do_GET(self):
        if self.limited("read"):
            return
        if self.path == "/v1/live":
            return self.reply(HTTPStatus.OK, {"status": "live"})
        if self.path == "/v1/ready":
            if self.server.store.ready():
                return self.reply(HTTPStatus.OK, {"status": "ready"})
            return self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"status": "unavailable"}, [("Retry-After", "1")])
        if self.server.panel and self.server.panel.serves(self.path):
            try:
                self.server.panel.get(self)
            except (OSError, sqlite3.Error):
                self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"error": "panel_unavailable"})
            return
        if self.path == "/v1/health":
            try:
                store = self.server.store
                store.public_snapshot()
                with self.server.metrics_lock:
                    metrics = self.server.metrics.copy()
                with store.cache_lock:
                    metrics.update(cache_hits=store.hits, cache_misses=store.misses)
                return self.reply(HTTPStatus.OK, {"status": "ok", "metrics": metrics})
            except sqlite3.Error:
                return self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"status": "unavailable"})
        path, _, query = self.path.partition("?")
        if path != "/v1/servers":
            self.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})
            return
        try:
            servers = self.server.store.public_snapshot()
            result = query_servers(query, servers) if query else {"servers": servers}
        except ValueError:
            self.reply(HTTPStatus.BAD_REQUEST, {"error": "invalid_query"})
            return
        except sqlite3.Error:
            self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"error": "directory_unavailable"})
            return
        headers = []
        if self.server.catalog_origin:
            headers.append(("Vary", "Origin"))
            if self.headers.get_all("Origin") == [self.server.catalog_origin]:
                headers.append(("Access-Control-Allow-Origin", self.server.catalog_origin))
        self.reply(HTTPStatus.OK, result, headers)

    def player_request(self):
        try:
            if not self.server.tls and not ipaddress.ip_address(self.client_address[0]).is_loopback:
                return self.reply(HTTPStatus.FORBIDDEN, {"error": "tls_required"})
            body = self.read_json()
            local = self.path == "/v1/player/local-invite"
            if local:
                if self.server.server_address[0] != "127.0.0.1" or self.client_address[0] != "127.0.0.1":
                    return self.reply(HTTPStatus.FORBIDDEN, {"error": "local_only"})
                if (not isinstance(body, dict) or set(body) != {"port"} or
                        type(body["port"]) is not int or not 1 <= body["port"] <= 65535):
                    raise ValueError("Expected a local UDP port")
            if self.path == "/v1/player/login" and isinstance(body, dict) and set(body) == {"name", "password"}:
                result = self.server.players.login(self.client_address[0], **body)
            elif (self.path == "/v1/player/activate" and isinstance(body, dict)
                  and set(body) == {"name", "password", "code"}):
                result = self.server.players.redeem(self.client_address[0], **body)
            elif (local or (self.path in ("/v1/player/session", "/v1/player/logout", "/v1/player/invite") and body == {}) or
                  (self.path == "/v1/player/profile" and isinstance(body, dict) and set(body) == {"name", "mode"})):
                headers = self.headers.get_all("Authorization") or []
                token = headers[0][7:] if len(headers) == 1 and headers[0].startswith("Bearer ") else ""
                result = self.server.players.session(token, logout=self.path.endswith("/logout"),
                                                     profile=body if self.path == "/v1/player/profile" else None)
                if result and (local or self.path == "/v1/player/invite"):
                    try:
                        game = self.server.game
                        result = game.invite(result["name"], local_port=body.get("port")) if game else None
                    except (ValueError, OSError, RecursionError):
                        return self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"error": "server_unavailable"})
                    if not result:
                        return self.reply(HTTPStatus.FORBIDDEN, {"error": "binding_required"})
            else:
                raise ValueError("Invalid account request")
            if not result:
                return self.reply(HTTPStatus.UNAUTHORIZED, {"error": "login_required"})
            self.reply(HTTPStatus.OK, result)
        except PermissionError:
            self.reply(HTTPStatus.TOO_MANY_REQUESTS, {"error": "rate_limited"}, [("Retry-After", "60")])
        except (ValueError, RecursionError, socket.timeout):
            self.reply(HTTPStatus.BAD_REQUEST, {"error": "invalid_data"})
        except sqlite3.Error:
            self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"error": "service_unavailable"})

    def do_POST(self):
        if self.limited("heartbeat" if self.path == "/v1/heartbeat" else "write"):
            return
        if self.path.startswith("/v1/player/"):
            return self.player_request()
        if self.server.panel and self.server.panel.serves(self.path):
            try:
                self.server.panel.post(self)
            except DirectoryConflict:
                self.reply(HTTPStatus.CONFLICT, {"error": "conflict"})
            except KeyError:
                self.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})
            except (ValueError, RecursionError, socket.timeout):
                self.reply(HTTPStatus.BAD_REQUEST, {"error": "invalid_data"})
            except (OSError, sqlite3.Error):
                self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"error": "panel_unavailable"})
            return
        if self.path not in ("/v1/heartbeat", "/v1/private"):
            self.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})
            return
        headers = self.headers.get_all("Authorization") or []
        if len(headers) != 1 or not headers[0].startswith("Bearer "):
            self.reply(HTTPStatus.UNAUTHORIZED, {"error": "unauthorized"})
            return
        try:
            data = self.read_json()
            if self.path == "/v1/private":
                if data != {}:
                    raise ValueError("Expected empty object")
                entry = self.server.store.discover(headers[0][7:])
                if not entry:
                    return self.reply(HTTPStatus.UNAUTHORIZED, {"error": "unauthorized"})
                return self.reply(HTTPStatus.OK, {"server": entry})
            if not isinstance(data, dict) or set(data) != {"players", "capacity", "online"}:
                raise ValueError("Invalid status record")
            managed = self.server.panel.managed if self.server.panel else None
            accepted = self.server.store.heartbeat(headers[0][7:], **data,
                                                   managed_id=tuple(managed) if isinstance(managed, dict) else
                                                   managed.entry if managed else None)
        except (ValueError, RecursionError, socket.timeout):
            self.reply(HTTPStatus.BAD_REQUEST, {"error": "invalid_status"})
            return
        except sqlite3.Error:
            self.reply(HTTPStatus.SERVICE_UNAVAILABLE, {"error": "directory_unavailable"})
            return
        if not accepted:
            self.reply(HTTPStatus.UNAUTHORIZED, {"error": "unauthorized"})
            return
        self.reply(HTTPStatus.NO_CONTENT)


def load_instances(path, bin_dir, store, stack):
    path = pathlib.Path(path).resolve()
    with path.open("rb") as stream:
        raw = stream.read(65537)
    if len(raw) > 65536:
        raise ValueError("Instance file too large")
    specs = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=unique_object)
    if not isinstance(specs, list) or not 1 <= len(specs) <= 16:
        raise ValueError("Expected 1..16 instances")
    instances, paths = {}, set()
    files = {"config", "resources", "join_key", "vehicle_db"}
    for spec in specs:
        if (not isinstance(spec, dict) or not {"entry", "config"} <= set(spec)
                or set(spec) - files - {"entry", "world", "world_capacity", "demo_vehicles"}
                or spec.get("world", "demo") not in ("demo", "empty")):
            raise ValueError("Invalid instance")
        store.validate_id(spec["entry"])
        if spec["entry"] in instances:
            raise ValueError("Duplicate instance")
        for field in files.intersection(spec):
            if not isinstance(spec[field], str) or not spec[field]:
                raise ValueError("Invalid file")
            spec[field] = (path.parent / spec[field]).resolve()
            if field in ("config", "vehicle_db"):
                if spec[field] in paths:
                    raise ValueError("Shared mutable file")
                paths.add(spec[field])
        instances[spec["entry"]] = stack.enter_context(ManagedServer(bin_dir, store=store, **spec))
    return instances


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--database", required=True)
    operations = parser.add_subparsers(dest="operation", required=True)
    serve = operations.add_parser("serve")
    serve.add_argument("--host", default="127.0.0.1", type=ipaddress.IPv4Address)
    serve.add_argument("--port", type=int, default=30201)
    serve.add_argument("--player-join-key", type=pathlib.Path)
    serve.add_argument("--player-status-file", type=pathlib.Path)
    serve.add_argument("--player-bindings", type=pathlib.Path)
    serve.add_argument("--player-bindings-tag")
    serve.add_argument("--tls-cert")
    serve.add_argument("--tls-key")
    serve.add_argument("--admin-origin")
    serve.add_argument("--catalog-origin", type=parse_catalog_origin,
                       help="Allow one HTTPS website to read the public server list")
    serve.add_argument("--manage-config")
    serve.add_argument("--manage-instances", type=pathlib.Path)
    serve.add_argument("--manage-bin", type=pathlib.Path,
                       default=pathlib.Path(__file__).resolve().parent.parent / "bin")
    serve.add_argument("--manage-resources")
    serve.add_argument("--manage-join-key")
    serve.add_argument("--manage-world", choices=("demo", "empty"), default="demo")
    serve.add_argument("--manage-world-capacity", type=int)
    serve.add_argument("--manage-demo-vehicles", type=int, metavar="1..32")
    serve.add_argument("--manage-vehicle-db", type=pathlib.Path, metavar="PATH")
    serve.add_argument("--manage-entry")
    enroll = operations.add_parser("enroll")
    enroll.add_argument("id")
    enroll.add_argument("name")
    enroll.add_argument("host")
    enroll.add_argument("port", type=int)
    enroll.add_argument("--private", action="store_true")
    operations.add_parser("access").add_argument("id")
    remove = operations.add_parser("remove")
    remove.add_argument("id")
    operations.add_parser("overview")
    rotate = operations.add_parser("rotate")
    rotate.add_argument("id")
    rotate.add_argument("revision", type=int)
    rotate.add_argument("output", type=pathlib.Path)
    operations.add_parser("list")
    metadata = operations.add_parser("metadata")
    metadata.add_argument("id")
    metadata.add_argument("region")
    metadata.add_argument("tags", nargs="*")
    category = operations.add_parser("category")
    category.add_argument("id")
    category.add_argument("code", choices=("rp", "racing", "sandbox"))
    language = operations.add_parser("language")
    language.add_argument("id")
    language.add_argument("code", choices=("es", "en", "pt", "fr", "de"))
    operator = operations.add_parser("operator")
    operator.add_argument("name")
    operator.add_argument("--role", choices=("admin", "viewer", "operator", "moderator"))
    operations.add_parser("player").add_argument("name")
    grant = operations.add_parser("player-grant")
    grant.add_argument("action", choices=("register", "recover"))
    grant.add_argument("name")
    grant.add_argument("output", type=pathlib.Path)
    for action in ("bindings-backup", "bindings-restore"):
        command = operations.add_parser(action)
        command.add_argument("--key", type=pathlib.Path, required=True)
        command.add_argument("source", type=pathlib.Path)
        command.add_argument("output", type=pathlib.Path)
        command.add_argument("--tag", required=action == "bindings-restore")
    args = parser.parse_args()
    try:
        if args.operation == "serve" and args.manage_vehicle_db is not None:
            directory_db = pathlib.Path(args.database).resolve()
            vehicle_db = args.manage_vehicle_db.resolve()
            if directory_db == vehicle_db or (
                directory_db.exists() and vehicle_db.exists() and directory_db.samefile(vehicle_db)
            ):
                raise ValueError("The vehicle database must be separate from the directory database")
        if args.operation in ("bindings-backup", "bindings-restore"):
            if not pathlib.Path(args.database).is_file():
                raise ValueError("Bindings require an existing directory")
            tag = copy_bindings(DirectoryStore(args.database), args.key, args.source, args.output, args.tag)
            print(tag)
            return 0
        store = DirectoryStore(args.database)
        if args.operation == "enroll":
            print(store.enroll(args.id, args.name, args.host, args.port, private=args.private))
        elif args.operation == "access":
            print(store.issue_access(args.id))
        elif args.operation == "remove":
            if not store.remove(args.id):
                raise ValueError("Server not enrolled")
        elif args.operation == "metadata":
            store.set_metadata(args.id, args.region, args.tags)
        elif args.operation == "category":
            store.set_category(args.id, args.code)
        elif args.operation == "language":
            store.set_language(args.id, args.code)
        elif args.operation == "overview":
            print(json.dumps(store.overview(), indent=2))
        elif args.operation == "rotate":
            try:
                store.change(args.id, args.revision, operator="cli", action="rotate", token_file=args.output)
            except KeyError as error:
                raise ValueError("Server not enrolled") from error
            print("Private presence token created.")
        elif args.operation == "list":
            print(json.dumps(store.list_servers(include_offline=True), indent=2))
        elif args.operation == "player-grant":
            PlayerAuth(store).issue_grant(args.name, args.action, args.output)
            print("Private player code created. Expires in 10 minutes.")
        elif args.operation in ("operator", "player"):
            password = getpass("Password: ")
            if password != getpass("Repeat password: "):
                raise ValueError("Passwords do not match")
            if args.operation == "player":
                PlayerAuth(store).set_password(args.name, password)
            else:
                OperatorAuth(store).set_password(args.name, password, role=args.role)
        else:
            if not 0 <= args.port <= 65535 or bool(args.tls_cert) != bool(args.tls_key):
                raise ValueError("Invalid port or TLS certificate/key pair")
            tls = None
            if args.tls_cert:
                tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
                tls.minimum_version = ssl.TLSVersion.TLSv1_2
                tls.load_cert_chain(args.tls_cert, args.tls_key)
            if not args.host.is_loopback and tls is None:
                raise ValueError("A non-loopback directory listener requires TLS")
            if args.manage_config and args.manage_instances:
                raise ValueError("Select a single server or an instance list")
            if (args.manage_config or args.manage_instances) and not args.admin_origin:
                raise ValueError("Management requires an authenticated panel")
            if not args.manage_config and (
                args.manage_resources or args.manage_join_key or args.manage_entry or args.manage_world != "demo"
                or args.manage_world_capacity is not None or args.manage_demo_vehicles is not None
                or args.manage_vehicle_db is not None
            ):
                raise ValueError("Management options require a managed configuration")
            with ExitStack() as stack:
                managed = None
                if args.manage_instances:
                    managed = load_instances(args.manage_instances, args.manage_bin, store, stack)
                if args.manage_config:
                    managed = stack.enter_context(ManagedServer(
                        args.manage_bin, args.manage_config, args.manage_resources, args.manage_join_key,
                        args.manage_world, store=store, entry=args.manage_entry,
                        world_capacity=args.manage_world_capacity, demo_vehicles=args.manage_demo_vehicles,
                        vehicle_db=args.manage_vehicle_db,
                    ))
                panel = PanelRoutes(args.admin_origin, store, managed) if args.admin_origin else None
                if panel and tls is not None and not panel.secure:
                    raise ValueError("Use an HTTPS panel origin with a TLS listener")
                sources = (args.player_join_key, args.player_status_file, args.player_bindings)
                if (any(sources) or args.player_bindings_tag is not None) and not all(sources):
                    raise ValueError("Player invitations require key, status file and bindings")
                game = (AccountInvitations(store, *sources, expected_tag=args.player_bindings_tag)
                        if all(sources) else None)
                server = stack.enter_context(DirectoryHTTPServer(
                    (str(args.host), args.port), store, tls, panel, catalog_origin=args.catalog_origin, game=game))
                print(f"VIMP directory listening on {server.server_address[0]}:{server.server_port}", flush=True)
                server.serve_forever()
    except KeyboardInterrupt:
        return 0
    except (ValueError, RecursionError, sqlite3.Error, OSError, EOFError) as error:
        parser.exit(1, f"{error}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
# ROCLIC
