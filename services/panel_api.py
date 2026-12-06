# ROCLIC
"""Authenticated routes for managing directory enrollments."""
import hmac
from http import HTTPStatus
from http.cookies import CookieError, SimpleCookie
import ipaddress
import pathlib
from urllib.parse import urlsplit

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
    def __init__(self, origin, store):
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
        self.store = store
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
    def get(self, handler):
        if not self.check_host(handler):
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "invalid_host"})
        if handler.path in PANEL_FILES:
            filename, content_type = PANEL_FILES[handler.path]
            data = (self.files / filename).read_bytes()
            return handler.send_body(HTTPStatus.OK, data, content_type, [
                ("Content-Security-Policy", POLICY), ("Referrer-Policy", "no-referrer"),
            ])
        session = self.auth.session(self.token(handler))
        if not session:
            return handler.reply(HTTPStatus.UNAUTHORIZED, {"error": "login_required"})
        if handler.path == "/v1/admin/session":
            return handler.reply(HTTPStatus.OK, {"name": session["name"], "csrf": session["csrf"]})
        if handler.path == "/v1/admin/servers":
            return handler.reply(HTTPStatus.OK, {"servers": self.store.list_servers(include_offline=True)})
        return handler.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})

    def post(self, handler):
        if not self.check_host(handler) or handler.headers.get_all("Origin") != [self.origin]:
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "invalid_origin"})
        if handler.path == "/v1/admin/login":
            return self.login(handler)
        token = self.token(handler)
        session = self.auth.session(token)
        if not session:
            return handler.reply(HTTPStatus.UNAUTHORIZED, {"error": "login_required"})
        csrf = handler.headers.get_all("X-VIMP-CSRF") or []
        if len(csrf) != 1 or not csrf[0].isascii() or not hmac.compare_digest(csrf[0], session["csrf"]):
            return handler.reply(HTTPStatus.FORBIDDEN, {"error": "invalid_csrf"})
        if handler.path == "/v1/admin/logout":
            self.auth.logout(token)
            return handler.reply(HTTPStatus.NO_CONTENT, headers=[self.cookie("", 0)])
        body = handler.read_json()
        if not isinstance(body, dict):
            raise ValueError("Invalid panel record")
        if handler.path == "/v1/admin/enroll":
            if set(body) != {"id", "name", "host", "port"}:
                raise ValueError("Invalid enrollment data")
            token = self.store.enroll(body["id"], body["name"], body["host"], body["port"])
            return handler.reply(HTTPStatus.CREATED, {"token": token})
        if handler.path == "/v1/admin/remove":
            if set(body) != {"id"} or not isinstance(body["id"], str):
                raise ValueError("Invalid server identifier")
            if not self.store.remove(body["id"]):
                return handler.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})
            return handler.reply(HTTPStatus.NO_CONTENT)
        return handler.reply(HTTPStatus.NOT_FOUND, {"error": "not_found"})

    def login(self, handler):
        body = handler.read_json()
        if not isinstance(body, dict) or set(body) != {"name", "password"}:
            raise ValueError("Invalid login data")
        session = self.auth.login(handler.client_address[0], body["name"], body["password"])
        if not session:
            return handler.reply(HTTPStatus.UNAUTHORIZED, {"error": "invalid_credentials"})
        token, csrf = session
        return handler.reply(HTTPStatus.OK, {"name": body["name"], "csrf": csrf},
                             headers=[self.cookie(token, SESSION_SECONDS)])
# ROCLIC
