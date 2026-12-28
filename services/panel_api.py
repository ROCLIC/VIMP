# ROCLIC
"""Authenticated routes for managing directory enrollments."""
from copy import copy
import hmac
from http import HTTPStatus
from http.cookies import CookieError, SimpleCookie
import ipaddress
import pathlib
from urllib.parse import urlsplit

from directory_store import DirectoryConflict
from panel_roles import Access, WRITES
from panel_config import settings, save_settings, backups, recover
from operator_auth import OperatorAuth, SESSION_SECONDS


PANEL_FILES = {
    "/panel": ("index.html", "text/html; charset=utf-8"),
    "/panel/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/panel/app.js": ("app.js", "text/javascript; charset=utf-8"),
}
POLICY = (
    "default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self'; "
    "base-uri 'none'; frame-ancestors 'none'; form-action 'self'"
)


class PanelRoutes:
    def __init__(self, origin, store, managed=None):
        url = urlsplit(origin)
        if (url.scheme not in {"http", "https"} or not url.hostname or url.username is not None
                or url.password is not None or url.path or url.query or url.fragment
                or (url.port is not None and not 1 <= url.port <= 65535)
                or origin != f"{url.scheme}://{url.netloc.lower()}"):
            raise ValueError("Expected a canonical panel origin")
        if url.scheme == "http" and not ipaddress.ip_address(url.hostname).is_loopback:
            raise ValueError("Remote panels require HTTPS")
        self.origin = origin
        self.host = url.netloc
        self.secure = url.scheme == "https"
        self.cookie_name = "__Host-vimp-admin" if self.secure else "vimp_admin"
        self.auth = OperatorAuth(store)
        self.access = Access(store)
        self.store = store
        self.managed = managed
        self.files = pathlib.Path(__file__).with_name("panel")

    def serves(self, path):
        return path in PANEL_FILES or path.startswith("/v1/admin/")

    def check_host(self, handler):
        return handler.headers.get_all("Host") == [self.host]

    def token(self, handler):
        headers = handler.headers.get_all("Cookie") or []
        if len(headers) != 1 or len(headers[0]) > 4096:
            return ""
        cookies = SimpleCookie()
        try:
            cookies.load(headers[0])
        except CookieError:
            return ""
        entry = cookies.get(self.cookie_name)
        return entry.value if entry else ""

    def cookie(self, token, seconds):
        value = f"{self.cookie_name}={token}; Max-Age={seconds}; Path=/; HttpOnly; SameSite=Strict"
        return ("Set-Cookie", value + ("; Secure" if self.secure else ""))

    # ROCLIC
    def select(self, handler):
        routes = copy(self)
        routes.instances = list(self.managed) if isinstance(self.managed, dict) else []
        headers = handler.headers.get_all("X-VIMP-Instance") or []
        if routes.instances:
            if not headers and handler.path == "/v1/admin/managed":
                headers = routes.instances[:1]
            routes.managed = self.managed.get(headers[0]) if len(headers) == 1 else None
        elif headers and (not self.managed or headers != [self.managed.entry]):
            routes.managed = None
        return routes

    def start_audit(self, handler, actor, operation):
        managed = operation.startswith("managed")
        target = (self.managed.entry or "@local") if managed and self.managed else (
            "@unknown" if managed else "@directory")
        handler.audit_id = self.store.begin_audit(actor, operation, target)
        handler.audit_detail = ""

    def get(self, handler):
        if not self.check_host(handler):
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "invalid_host"})
        if handler.path in PANEL_FILES:
            filename, content_type = PANEL_FILES[handler.path]
            data = (self.files / filename).read_bytes()
            return handler.send_body(HTTPStatus.OK, data, content_type, [
                ("Content-Security-Policy", POLICY), ("Referrer-Policy", "no-referrer"),
            ])
        token = self.token(handler)
        session = self.auth.session(token)
        if not session:
            return handler.reply(HTTPStatus.UNAUTHORIZED, {"error": "login_required"})
        if handler.path == "/v1/admin/session":
            return handler.reply(HTTPStatus.OK, {"name": session["name"], "csrf": session["csrf"]})
        identity = self.access.rights(session["name"])
        self = self.select(handler)
        session_tag = self.store.digest("panel-read:" + token)
        reads = {"/v1/admin/security": "audit", "/v1/admin/permissions": "roles",
                 "/v1/admin/managed/config": "config"}
        if handler.path in reads:
            self.start_audit(handler, session["name"], handler.path.removeprefix("/v1/admin/") + "/read")
        if handler.path in reads and reads[handler.path] not in identity["rights"]:
            self.store.record(session["name"], "denied", handler.path)
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "permission_denied"})
        if handler.path == "/v1/admin/permissions":
            return handler.reply(HTTPStatus.OK, self.access.operators())
        if handler.path == "/v1/admin/security":
            return handler.reply(HTTPStatus.OK, {"events": self.store.security_history()})
        if handler.path == "/v1/admin/servers":
            return handler.reply(HTTPStatus.OK, {"servers": self.store.list_servers(include_offline=True)})
        if handler.path == "/v1/admin/overview":
            overview = self.store.overview()
            if "audit" not in identity["rights"]:
                overview["activity"] = []
            else:
                self.store.audit_reads(session["name"], session_tag, "@directory", ["overview/audit/read"])
                overview["audit"] = self.store.recent_audit()
            return handler.reply(HTTPStatus.OK, overview)
        if self.managed and handler.path == "/v1/admin/managed/config":
            try:
                return handler.reply(HTTPStatus.OK, dict(settings(self.managed), backups=backups(self.managed)))
            except (ValueError, RecursionError):
                return handler.reply(HTTPStatus.CONFLICT, {"error": "invalid_configuration"})
        if handler.path == "/v1/admin/managed":
            state = self.snapshot(identity)
            if state is not None:
                actions = []
                if "logs" in identity["rights"]:
                    actions.append("managed/logs/read")
                if "bans" in state:
                    actions.append("managed/bans/read")
                if actions:
                    self.store.audit_reads(session["name"], session_tag, self.managed.entry or "@local", actions)
            return handler.reply(HTTPStatus.OK, {"managed": state, "instances": self.instances, **identity})
        return handler.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})

    def snapshot(self, identity):
        if not self.managed:
            return None
        state = self.managed.snapshot()
        limit = self.store.threshold(self.managed.entry or "@local")
        state["threshold"] = limit
        state["crowded"] = bool(state["state"] == "running" and state["capacity"]
                                and state["players"] * 100 >= state["capacity"] * limit)
        if "logs" not in identity["rights"]:
            state["logs"] = []
        if "moderate" in identity["rights"] and self.managed.entry and self.managed.join_key:
            state["bans"] = self.store.active_bans(self.managed.entry)
            state["allowlist"] = self.store.allowlist(self.managed.entry)
        return state

    def post(self, handler):
        if not self.check_host(handler) or handler.headers.get_all("Origin") != [self.origin]:
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "invalid_origin"})
        if handler.path == "/v1/admin/login":
            return self.login(handler)
        token = self.token(handler)
        session = self.auth.session(token)
        if not session:
            return handler.reply(HTTPStatus.UNAUTHORIZED, {"error": "login_required"})
        operation = handler.path.removeprefix("/v1/admin/")
        self = self.select(handler)
        if operation in WRITES or operation == "logout":
            self.start_audit(handler, session["name"], operation)
        csrf = handler.headers.get_all("X-VIMP-CSRF") or []
        if len(csrf) != 1 or not csrf[0].isascii() or not hmac.compare_digest(csrf[0], session["csrf"]):
            self.store.security_event("csrf_denied", session["name"])
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "invalid_csrf"})
        if handler.path == "/v1/admin/logout":
            self.auth.logout(token)
            self.store.security_event("logout", session["name"])
            return handler.reply(HTTPStatus.NO_CONTENT, headers=[self.cookie("", 0)])
        body = handler.read_json()
        if not isinstance(body, dict):
            raise ValueError("Invalid panel record")
        identity = self.access.rights(session["name"])
        permission = WRITES.get(operation)
        if body.get("action") in ("start", "restart", "stop", "ban", "unban", "restore", "create",
                                   "allow", "disallow", "restrict", "unrestrict"):
            handler.audit_detail = body["action"]
        if not permission:
            return handler.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})
        if permission not in identity["rights"]:
            self.store.record(session["name"], "denied", handler.path)
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "permission_denied"})
        if operation == "audit/search":
            return handler.reply(HTTPStatus.OK, self.store.search_audit(body, handler.audit_id))
        if self.managed and handler.path == "/v1/admin/managed/threshold":
            if set(body) != {"percent"} or type(body["percent"]) is not int or not 1 <= body["percent"] <= 100:
                raise ValueError("Invalid percentage")
            scope = self.managed.entry or "@local"
            self.store.threshold(scope, body["percent"])
            self.store.record(session["name"], "threshold", scope)
            return handler.reply(HTTPStatus.OK, {"managed": self.snapshot(identity)})
        if self.managed and handler.path == "/v1/admin/managed/backup":
            try:
                key = recover(self.managed, body)
            except DirectoryConflict:
                raise
            except (ValueError, RecursionError):
                return handler.reply(HTTPStatus.BAD_REQUEST, {"error": "invalid_backup"})
            self.store.record(session["name"], "backup_" + body["action"], key[:16])
            return handler.reply(HTTPStatus.OK, {"id": key})
        if handler.path == "/v1/admin/permissions":
            return handler.reply(HTTPStatus.OK, self.access.assign(session["name"], body))
        if self.managed and handler.path == "/v1/admin/managed/config":
            saved = save_settings(self.managed, body)
            self.store.record(session["name"], "configure", self.managed.entry or "dedicated")
            return handler.reply(HTTPStatus.OK, saved)
        if self.managed and handler.path == "/v1/admin/managed/schedule":
            if set(body) != {"generation", "seconds"}:
                raise ValueError("Invalid restart request")
            name, scope = session["name"], self.managed.entry or "dedicated"
            def dispatch(action):
                if action == "scheduled_restart":
                    event = self.store.begin_audit(name, "managed/dispatch", scope)
                    if "process" not in self.access.rights(name)["rights"]:
                        self.store.finish_audit(event, HTTPStatus.FORBIDDEN, "restart")
                        raise PermissionError("Restart permission revoked")
                    self.store.record(name, action, scope)
                    self.store.finish_audit(event, HTTPStatus.ACCEPTED, "restart")
                else:
                    self.store.record(name, action, scope)
            self.managed.schedule(**body, audit=dispatch)
            return handler.reply(HTTPStatus.OK, {"managed": self.snapshot(identity)})
        if self.managed and handler.path == "/v1/admin/managed/command":
            if (set(body) != {"generation", "name", "argument"} or not isinstance(body["name"], str)
                    or not isinstance(body["argument"], str) or len(body["argument"].encode("utf-8")) > 128
                    or (body["argument"] and not body["argument"].isprintable())):
                raise ValueError("Invalid resource command")
            parts = body["name"].split(":")
            if len(parts) != 2:
                raise ValueError("Expected resource:command")
            for item in parts:
                self.store.validate_id(item)
            try:
                number = self.managed.control(action="command", **body)
            except DirectoryConflict as error:
                code = {"Action rejected": "command_rejected", "Missing acknowledgement": "unconfirmed"}
                return handler.reply(HTTPStatus.CONFLICT, {"error": code.get(str(error), "conflict")})
            self.store.record(session["name"], "command_queued", body["name"])
            return handler.reply(HTTPStatus.OK, {"sequence": number})
        if self.managed and handler.path == "/v1/admin/managed/resource":
            if set(body) != {"generation", "resource", "action"} or body["action"] not in ("start", "stop", "restart"):
                raise ValueError("Invalid resource request")
            self.store.validate_id(body["resource"])
            self.managed.control(**body)
            self.store.record(session["name"], "resource_" + body["action"], body["resource"])
            return handler.reply(HTTPStatus.OK, {"managed": self.snapshot(identity)})
        if self.managed and handler.path == "/v1/admin/managed/kick":
            if set(body) != {"generation", "session"} or type(body["session"]) is not int or body["session"] < 1:
                raise ValueError("Invalid session")
            self.managed.control(body["generation"], action="kick", session=body["session"])
            self.store.record(session["name"], "kick", str(body["session"]))
            return handler.reply(HTTPStatus.OK, {"managed": self.snapshot(identity)})
        if handler.path == "/v1/admin/enroll":
            if (set(body) - {"listed", "catalog"} != {"id", "name", "host", "port"} or
                    type(body.get("listed", True)) is not bool or
                    ("catalog" in body and not isinstance(body["catalog"], dict))):
                raise ValueError("Invalid enrollment data")
            token = self.store.enroll(body["id"], body["name"], body["host"], body["port"],
                                      operator=session["name"], private=not body.get("listed", True),
                                      catalog=body.get("catalog"))
            return handler.reply(HTTPStatus.CREATED, {"token": token})
        if handler.path in {"/v1/admin/edit", "/v1/admin/rotate", "/v1/admin/remove"}:
            return self.change_entry(handler, body, session["name"])
        if self.managed and handler.path == "/v1/admin/managed/action":
            if set(body) != {"action"} or body["action"] not in ("start", "stop", "restart"):
                raise ValueError("Invalid managed action")
            verb = body["action"]
            self.store.record(session["name"], f"{verb}_requested", self.managed.entry or "dedicated")
            self.managed.action(verb)
            return handler.reply(HTTPStatus.ACCEPTED, {"managed": self.snapshot(identity)})
        if self.managed and handler.path == "/v1/admin/managed/moderate":
            scope = self.managed.entry
            if not scope or not self.managed.join_key:
                return handler.reply(HTTPStatus.FORBIDDEN, {"error": "private_entry_required"})
            action = body.get("action")
            if ((action in ("restrict", "unrestrict") and set(body) == {"action"}) or
                    (action in ("allow", "disallow") and set(body) == {"action", "name"})):
                self.store.change_allowlist(scope, action, name=body.get("name"), operator=session["name"])
                return handler.reply(HTTPStatus.OK, {"updated": True})
            if body.get("action") == "ban" and set(body) == {"action", "name", "seconds"}:
                expires = self.store.ban(scope, body["name"], body["seconds"], operator=session["name"])
            elif body.get("action") == "unban" and set(body) == {"action", "name"}:
                self.store.unban(scope, body["name"], operator=session["name"])
                expires = None
            else:
                raise ValueError("Invalid moderation request")
            return handler.reply(HTTPStatus.OK, {"expires": expires})
        if self.managed and handler.path == "/v1/admin/managed/invite":
            if set(body) != {"name", "seconds"}:
                raise ValueError("Invalid invitation request")
            token = self.managed.invite(**body)
            self.store.record(session["name"], "invite", self.managed.entry or "dedicated")
            return handler.reply(HTTPStatus.CREATED, {"token": token})
        return handler.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})

    def change_entry(self, handler, body, operator):
        action = handler.path.rsplit("/", 1)[-1]
        if action == "remove" and set(body) == {"id"}:
            self.store.validate_id(body["id"])
            if not self.store.remove(body["id"], operator=operator):
                raise KeyError(body["id"])
            return handler.reply(HTTPStatus.NO_CONTENT)
        required = {"id", "revision"}
        if action == "edit":
            required |= {"name", "host", "port", "listed"}
            if "catalog" in body and isinstance(body["catalog"], dict):
                required.add("catalog")
        if set(body) != required:
            raise ValueError("Invalid directory record")
        server_id = body.pop("id")
        token = self.store.change(server_id, operator=operator, action=action, **body)
        if token:
            # Rotation increments the revision once in the checked transaction.
            return handler.reply(HTTPStatus.OK, {"token": token, "revision": body["revision"] + 1})
        return handler.reply(HTTPStatus.NO_CONTENT)

    def login(self, handler):
        body = handler.read_json()
        if not isinstance(body, dict) or set(body) != {"name", "password"}:
            raise ValueError("Invalid login data")
        try:
            session = self.auth.login(handler.client_address[0], body["name"], body["password"],
                                      previous=self.token(handler))
        except PermissionError:
            self.store.security_event("login_limited")
            return handler.reply(HTTPStatus.TOO_MANY_REQUESTS, {"error": "rate_limited"})
        if not session:
            self.store.security_event("login_failed")
            return handler.reply(HTTPStatus.UNAUTHORIZED, {"error": "invalid_credentials"})
        self.store.security_event("login_ok", body["name"])
        token, csrf = session
        return handler.reply(HTTPStatus.OK, {"name": body["name"], "csrf": csrf},
                             headers=[self.cookie(token, SESSION_SECONDS)])
# ROCLIC
