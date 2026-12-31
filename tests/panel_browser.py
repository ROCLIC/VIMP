# ROCLIC
"""End-to-end operations on a disposable VIMP instance through the web panel."""
import argparse
import hashlib
from contextlib import ExitStack
import json
import os
from pathlib import Path
import secrets
import subprocess
import socket
import sys
import tempfile
import threading

from playwright.sync_api import expect, sync_playwright

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SERVICES = ROOT / "services"


def free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def journey(page, origin, password, screenshot, binary, port, config, *, legacy_form=False):
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    response = page.goto(origin + "/panel")
    policy = response.headers["content-security-policy"]
    assert "script-src 'self'" in policy and "'unsafe-eval'" not in policy
    page.fill('#login-form [name="name"]', "operator")
    page.fill('#login-form [name="password"]', password)
    page.click('#login-form button')
    expect(page.locator("#summary-state")).to_have_text("Detenido")
    expect(page.locator("#summary-presence")).to_have_text("Inactiva")
    page.click("#start-server")
    expect(page.locator("#summary-state")).to_have_text("En ejecución", timeout=15000)
    expect(page.locator("#summary-load")).to_have_text("0 / 32")
    expect(page.locator("#summary-presence")).to_have_text("Anunciada")
    expect(page.locator("#summary-health")).to_contain_text("Directorio y base de datos disponibles")
    expect(page.locator("#online-count")).to_have_text("1")
    page.route("**/v1/admin/overview", lambda route: route.abort())
    page.click("#refresh")
    expect(page.locator("#summary")).to_have_attribute("data-health", "warning")
    expect(page.locator("#summary-health")).to_contain_text("Sin comunicación")
    expect(page.locator("#summary-metrics")).to_be_empty()
    for metric in ("cpu", "ram", "peak"):
        expect(page.locator("#summary-" + metric)).to_have_text("—")
    page.unroute("**/v1/admin/overview")
    page.click("#refresh")
    expect(page.locator("#summary")).to_have_attribute("data-health", "ok")
    expect(page.locator("#summary-state")).to_have_text("En ejecución")
    if screenshot:
        page.screenshot(path=screenshot)
    page.set_viewport_size({"width": 390, "height": 844})
    assert page.evaluate("() => document.documentElement.scrollWidth <= innerWidth")
    page.set_viewport_size({"width": 1360, "height": 900})
    page.fill('#list-form [name="name"]', "Harbor")
    for selector, result in (('#list-form [value="allow"]', "inactiva · 1"),
                             ("#toggle-list", "Lista activa · 1"),
                             ("#toggle-list", "Lista inactiva · 1"),
                             ('#list-form [value="disallow"]', "inactiva · 0")):
        page.click(selector)
        page.click("#confirm-action")
        expect(page.locator("#list-count")).to_contain_text(result)
        expect(page.locator("#allowed-players")).to_have_text("harbor" if result.endswith("1") else "")
    for operation in ("ban", "unban"):
        page.fill(f'#{operation}-form [name="name"]', "Harbor")
        page.click(f"#{operation}-form button")
        page.click("#confirm-action")
        expect(page.locator("#ban-count")).to_contain_text("1" if operation == "ban" else "0")
        if operation == "ban":
            expect(page.locator("#active-bans")).to_contain_text("harbor")
    history = page.locator("#activity").inner_text()
    assert history.index("Restituyó") < history.index("Suspendió")
    page.fill('#invite-form [name="name"]', "Harbor")
    page.click("#invite-form button")
    expect(page.locator("#secret-dialog")).to_be_visible()
    ticket = page.input_value("#secret-value")
    page.keyboard.press("Escape")
    suffix = ".exe" if sys.platform == "win32" else ""
    with subprocess.Popen([binary / ("vimp-client" + suffix), "--port", str(port),
                           "--name", "Harbor", "--run-for-ms", "40000"],
                          env=dict(os.environ, VIMP_JOIN_TICKET=ticket),
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          encoding="utf-8") as client:
        try:
            page.click("#refresh")
            expect(page.locator("#roster")).to_contain_text("Harbor", timeout=12000)
            page.fill('#alert-form [name="percent"]', "3")
            page.click("#alert-form button")
            expect(page.locator("#occupancy-alert")).to_contain_text("3 %", timeout=12000)
            api = page.context.request
            state = api.get(origin + "/v1/admin/managed").json()["managed"]
            expect(page.locator("#summary-metrics")).to_contain_text("mensajes/s")
            expect(page.locator("#summary-metrics")).to_contain_text("KiB")
            expect(page.locator("#summary-cpu")).to_contain_text("núcleos")
            for metric in ("ram", "peak"):
                expect(page.locator("#summary-" + metric)).to_contain_text("MiB")
            assert state["metrics"]["cpu_cores"] >= 0
            assert state["metrics"]["rss_bytes"] > 0 and state["metrics"]["peak_rss_bytes"] > 0
            assert state["metrics"]["interval_s"] > 0
            assert state["metrics"]["world_bytes"] > 0
            assert state["resources"][0]["heap_bytes"] > 0
            body = {"session": state["roster"][0]["session"], "generation": state["generation"]}
            def post(api, route, data, csrf=""):
                return api.post(origin + "/v1/admin/" + route, data=data,
                                headers={"Origin": origin, "X-VIMP-CSRF": csrf})
            viewer = page.context.browser.new_context()
            try:
                login = post(viewer.request, "login", {"name": "reader", "password": password})
                assert login.ok
                assert viewer.request.get(origin + "/v1/admin/managed").json()["managed"]["roster"]
                assert "bans" not in viewer.request.get(origin + "/v1/admin/managed").json()["managed"]
                assert not viewer.request.get(origin + "/v1/admin/overview").json()["activity"]
                reader = login.json()["csrf"]
                def attempt():
                    return post(viewer.request, "managed/kick", dict(body, generation="old"), reader).status
                assert post(viewer.request, "managed/kick", body, reader).status == 403
                grant = page.locator('[data-grant="kick"]')
                grant.click()
                expect(grant).to_contain_text("Revocar")
                assert attempt() == 409
                grant.click()
                expect(grant).to_contain_text("Conceder")
                assert attempt() == 403
                for role, expected in (("moderator", 409), ("operator", 403), ("viewer", 403)):
                    page.select_option("#access-role", role)
                    with page.expect_response(lambda r: r.url.endswith("/permissions") and
                                              r.request.method == "POST") as changed:
                        page.click("#assign-role")
                    assert changed.value.json()["role"] == role
                    expect(page.locator("#access-role")).to_be_enabled()
                    expect(page.locator("#access-role")).to_have_value(role)
                    expect(page.locator("#notice")).to_contain_text("Permisos actualizados")
                    assert attempt() == expected
                    assert viewer.request.get(origin + "/v1/admin/permissions").status == 403
                    assert post(viewer.request, "managed/action", {"action": "start"}, reader).status == (
                        409 if role == "operator" else 403)
                    assert post(viewer.request, "permissions", {"name": "reader", "role": "admin"},
                                reader).status == 403
            finally:
                viewer.close()
            csrf = api.get(origin + "/v1/admin/session").json()["csrf"]
            assert post(api, "managed/kick", dict(body, generation="stale"), csrf).status == 409
            assert client.poll() is None
            page.click("#roster button")
            page.click("#confirm-action")
            output, _ = client.communicate(timeout=6)
            assert client.returncode != 0 and "Removed by operator" in output, output
            expect(page.locator("#roster")).not_to_contain_text("Harbor")
            expect(page.locator("#occupancy-alert")).to_be_hidden(timeout=12000)
            assert post(api, "managed/threshold", {"percent": 101}, csrf).status == 400
            assert post(api, "managed/kick", body, csrf).status == 409
        finally:
            if client.poll() is None:
                client.terminate()
    resources = page.locator("#resource-list")
    expect(resources).to_contain_text("Activo")
    pid = page.locator("#runtime-pid").inner_text()
    for action, verb, expected in (("stop", "Detener", "Detenido"), ("start", "Iniciar", "Activo"),
                                   ("restart", "Reiniciar", "Activo")):
        page.get_by_role("button", name=verb + " recurso harbor").click()
        # The active state and success notice can both belong to the prior start.
        with page.expect_response(lambda r: r.url == origin + "/v1/admin/managed/resource"
                                  and r.request.method == "POST"
                                  and r.request.post_data_json.get("action") == action, timeout=4000) as operation:
            page.click("#confirm-action")
        response = operation.value
        assert response.status == 200, (action, response.status, response.json().get("error"))
        applied = response.json()["managed"]
        assert applied["generation"] == state["generation"]
        harbor = next(item for item in applied["resources"] if item["name"] == "harbor")
        assert harbor["active"] == (action != "stop") and not harbor["failed"]
        expect(resources).to_contain_text(expected)
        expect(page.locator("#notice")).to_contain_text("confirmada")
        assert page.locator("#runtime-pid").inner_text() == pid
    page.fill('#command-form [name="name"]', "harbor:echo")
    page.fill('#command-form [name="argument"]', "hello")
    with page.expect_response(lambda r: r.url == origin + "/v1/admin/managed/command"
                              and r.request.method == "POST", timeout=4000) as command:
        page.click("#command-form button")
    reply = command.value
    assert reply.status == 200, (reply.status, reply.json().get("error"))
    order = str(reply.json()["sequence"])
    expect(page.locator("#runtime-log")).to_contain_text("received hello", timeout=4000)
    expect(page.locator("#notice")).to_contain_text("Orden " + order + " en cola")
    expect(page.locator("#runtime-log")).to_contain_text("#" + order + " command harbor:echo OK")
    page.fill("#log-query", "#" + order + " ")
    expect(page.locator("#runtime-log")).to_contain_text("command harbor:echo OK")
    expect(page.locator("#runtime-log")).not_to_contain_text("hello")
    page.fill("#log-query", "")
    expect(page.locator("#runtime-log")).to_contain_text("received hello")
    page.fill('#command-form [name="name"]', "harbor:unknown")
    page.click("#command-form button")
    expect(page.locator("#notice")).to_contain_text("rechazó la orden")
    expect(page.locator("#runtime-log")).to_contain_text("harbor:unknown REJECTED")
    for name, expected in (("harbor:unknown", 409), ("bad", 400)):
        rejected = post(api, "managed/command", {"name": name, "generation": state["generation"],
                                                "argument": ""}, csrf)
        assert rejected.status == expected, (name, rejected.status, rejected.json().get("error"))
    page.click("#schedule-save")
    expect(page.locator("#restart-at")).to_contain_text("Reinicio previsto")
    page.fill('#schedule-form [name="seconds"]', "120")
    page.click("#schedule-save")
    expect(page.locator("#notice")).to_contain_text("programado")
    if not legacy_form:
        # Hold a real pre-cancellation snapshot until after the POST completes.
        page.evaluate("""() => {
          const fetchNow = window.fetch;
          const held = new Promise(resolve => { window.releaseSnapshot = resolve; });
          window.fetch = async (...args) => {
            const response = await fetchNow(...args);
            if (args[0] === "/v1/admin/managed") {
              window.fetch = fetchNow;
              document.body.dataset.snapshotReady = "true";
              await held;
            }
            return response;
          };
          window.pendingSnapshot = refresh(true);
        }""")
        expect(page.locator("body")).to_have_attribute("data-snapshot-ready", "true")
    page.click("#schedule-cancel")
    expect(page.locator("#notice")).to_contain_text("cancelada")
    if not legacy_form:
        after_release = page.evaluate("""async () => {
          window.releaseSnapshot();
          await window.pendingSnapshot;
          return document.getElementById("restart-at").textContent;
        }""")
        assert "Sin reinicio" in after_release, after_release
    expect(page.locator("#restart-at")).to_contain_text("Sin reinicio")
    page.click("#stop-server")
    page.click("#confirm-action")
    expect(page.locator("#summary-state")).to_have_text("Detenido", timeout=15000)
    expect(page.locator("#summary-load")).to_have_text("—")
    expect(page.locator("#online-count")).to_have_text("0")
    page.click("#configuration summary")
    save = page.locator("#configuration-form button")
    expect(save).to_be_enabled()
    page.click("#add-server")
    for field, value in {"id": "demo", "name": "Demo", "host": "127.0.0.2", "port": "30121"}.items():
        page.fill(f'#server-form [name="{field}"]', value)
    if legacy_form:
        expect(page.locator('#server-form [name="name"]')).to_have_value("Demo")
        for field in ("region", "language", "category", "tags"):
            expect(page.locator(f'#server-form [name="{field}"]')).to_have_count(0)
    else:
        page.fill('#server-form [name="region"]', "co")
        page.select_option('#server-form [name="language"]', "es")
        page.select_option('#server-form [name="category"]', "rp")
        page.fill('#server-form [name="tags"]', "Puerto, urbano")
        page.uncheck('#server-form [name="listed"]')
    page.click("#save-server")
    expect(page.locator("#secret-dialog")).to_be_visible()
    token = page.input_value("#secret-value")
    assert len(token) == 43
    page.keyboard.press("Escape")
    page.click('[aria-label="Editar demo"]')
    if legacy_form:
        expect(page.locator('#server-form [name="name"]')).to_have_value("Demo")
        for field in ("region", "language", "category", "tags"):
            expect(page.locator(f'#server-form [name="{field}"]')).to_have_count(0)
    else:
        expect(page.locator('#server-form [name="region"]')).to_have_value("CO")
        expect(page.locator('#server-form [name="language"]')).to_have_value("es")
        expect(page.locator('#server-form [name="category"]')).to_have_value("rp")
        expect(page.locator('#server-form [name="tags"]')).to_have_value("puerto, urbano")
        expect(page.locator('#server-form [name="listed"]')).not_to_be_checked()
        page.check('#server-form [name="listed"]')
    page.fill('#server-form [name="name"]', "Laguna")
    page.click("#save-server")
    expect(page.locator("#servers")).to_contain_text("Laguna")
    # Delay the overview that follows rotation, so the next action must use
    # the committed revision even when the directory snapshot is still in flight.
    page.evaluate("""() => {
        const original = window.fetch;
        let rotating = false;
        let release;
        window.fetch = async (...args) => {
            const response = await original(...args);
            if (response.url.endsWith("/admin/rotate")) rotating = true;
            if (rotating && response.url.endsWith("/admin/overview")) {
                window.fetch = original;
                await new Promise(resolve => {
                    release = resolve;
                    // Signal only after the response is held. Polling JS text violates the panel CSP.
                    document.documentElement.dataset.overviewHeld = "true";
                });
            }
            return response;
        };
        window.restoreOverview = () => {
            window.fetch = original;
            delete document.documentElement.dataset.overviewHeld;
            release?.();
        };
    }""")
    try:
        page.click('[aria-label="Renovar token de demo"]')
        with page.expect_response(origin + "/v1/admin/rotate") as rotation:
            page.click("#confirm-action")
        assert rotation.value.status == 200
        expect(page.locator("#secret-dialog")).to_be_visible()
        assert page.input_value("#secret-value") != token
        page.keyboard.press("Escape")
        page.click('[aria-label="Retirar demo"]')
        expect(page.locator("html")).to_have_attribute("data-overview-held", "true", timeout=4000)
        with page.expect_response(origin + "/v1/admin/remove") as removal:
            page.click("#confirm-action")
        removed = removal.value
        assert removed.status == 204, (removed.status, removed.request.post_data_json["revision"])
        assert removed.request.post_data_json["revision"] == rotation.value.json()["revision"] == 2
        expect(page.locator("#servers")).not_to_contain_text("Laguna")
    finally:
        page.evaluate("() => window.restoreOverview()")
    expect(page.locator("html")).not_to_have_attribute("data-overview-held", "true")
    expect(page.locator("#servers")).not_to_contain_text("Laguna")
    original = config.read_bytes()
    page.click("#backup-create")
    expect(page.locator("#notice")).to_contain_text("Copia verificada")
    saved = page.input_value("#backup-list")
    before = api.get(origin + "/v1/admin/managed/config").json()
    page.fill('#configuration-form [name="tickRate"]', "10")
    page.fill('#configuration-form [name="snapshotRateHz"]', "20")
    save.click()
    expect(page.locator("#notice")).to_contain_text("Revisa")
    assert api.get(origin + "/v1/admin/managed/config").json() == before
    page.fill('#configuration-form [name="tickRate"]', "30")
    page.fill('#configuration-form [name="maxPlayers"]', "24")
    save.click()
    expect(page.locator("#notice")).to_contain_text("guardada")
    before.pop("backups")
    assert post(api, "managed/config", before, csrf).status == 409
    page.click("#start-server")
    expect(page.locator("#summary-load")).to_have_text("0 / 24", timeout=15000)
    expect(save).to_be_disabled()
    page.click("#stop-server")
    page.click("#confirm-action")
    expect(page.locator("#summary-state")).to_have_text("Detenido", timeout=15000)
    expect(page.locator("#audit")).to_contain_text("reader · puerto · managed/kick  · HTTP 403")
    assert ticket not in page.locator("#audit").text_content()
    page.locator("#activity-section details").evaluate("(node) => node.open = true")
    page.fill('#audit-search [name="operator"]', "reader")
    page.fill('#audit-search [name="operation"]', "managed/kick")
    page.fill('#audit-search [name="result"]', "403")
    page.click('#audit-search button[type="submit"]')
    expect(page.locator("#audit-status")).to_contain_text("Operaciones en esta")
    expect(page.locator("#audit")).to_contain_text("reader · puerto · managed/kick  · HTTP 403")
    assert ticket not in page.locator("#audit").text_content()
    page.fill('#audit-search [name="operator"]', "absent")
    page.click('#audit-search button[type="submit"]')
    expect(page.locator("#audit-status")).to_have_text("Sin coincidencias")
    expect(page.locator("#audit li")).to_have_count(0)
    page.click("#audit-live")
    expect(page.locator("#audit")).to_contain_text("reader · puerto · managed/kick")
    page.locator("#activity-section details").evaluate("(node) => node.open = false")
    copy = config.with_name(config.name + ".backups") / saved
    assert copy.read_bytes() == original
    changed = config.read_bytes()
    copy.write_bytes(b"{}")
    for text in ("Revisa", "restaurada"):
        page.click("#backup-restore")
        page.click("#confirm-action")
        expect(page.locator("#notice")).to_contain_text(text)
        if text == "Revisa":
            assert config.read_bytes() == changed
            copy.write_bytes(original)
    assert config.read_bytes() == original
    expect(page.locator('#configuration-form [name="maxPlayers"]')).to_have_value("32")
    with page.expect_navigation():
        page.click("#logout")
    assert api.get(origin + "/v1/admin/session").status == 401
    expect(page.locator("#runtime-log")).to_be_empty()
    expect(page.locator("#activity")).to_be_empty()
    expect(page.locator("#login")).to_be_visible()
    assert not errors, errors


def fleet_journey(page, origin, password, service, config, binary, port):
    from directory_server import load_instances
    from panel_api import PanelRoutes

    store = service.store
    other = free_port()
    while other == port:
        other = free_port()
    store.enroll("sierra", "Sierra", "127.0.0.1", other)
    config.with_name("other.json").write_text(json.dumps({"host": "127.0.0.1", "port": other}))
    listing = config.with_name("instances.json")
    listing.write_text(json.dumps([{"entry": "puerto", "config": config.name},
                                   {"entry": "sierra", "config": "other.json"}]))
    with ExitStack() as stack:
        fleet = load_instances(listing, binary, store, stack)
        service.panel = PanelRoutes(origin, store, fleet)
        page.fill('#login-form [name="name"]', "operator")
        page.fill('#login-form [name="password"]', password)
        page.click('#login-form button')
        expect(page.locator("#instance")).to_have_value("puerto")
        api = page.context.request
        csrf = api.get(origin + "/v1/admin/session").json()["csrf"]
        for instance in (None, "invalid"):
            headers = {"Origin": origin, "X-VIMP-CSRF": csrf}
            if instance:
                headers["X-VIMP-Instance"] = instance
            assert api.post(origin + "/v1/admin/managed/action", data={"action": "start"},
                            headers=headers).status == 404
        def select(entry):
            with page.expect_navigation():
                page.select_option("#instance", entry)
            expect(page.locator("#summary-title")).to_have_text(entry)
        for entry in ("puerto", "sierra"):
            if entry == "sierra":
                select(entry)
            expect(page.locator("#summary-state")).to_have_text("Detenido")
            page.click("#start-server")
            expect(page.locator("#summary-state")).to_have_text("En ejecución", timeout=15000)
        first, second = [item.snapshot()["pid"] for item in fleet.values()]
        assert first and second and first != second
        select("puerto")
        page.click("#stop-server")
        page.click("#confirm-action")
        expect(page.locator("#summary-state")).to_have_text("Detenido", timeout=15000)
        assert fleet["sierra"].snapshot()["pid"] == second
        select("sierra")
        expect(page.locator("#summary-state")).to_have_text("En ejecución")
        page.click("#stop-server")
        page.click("#confirm-action")
        expect(page.locator("#summary-state")).to_have_text("Detenido", timeout=15000)
        page.click("#logout")
        expect(page.locator("#login")).to_be_visible()


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--browser", type=Path)
    parser.add_argument("--screenshot", type=Path)
    parser.add_argument("--services", type=Path, default=DEFAULT_SERVICES,
                        help="Panel and directory from a trusted installed distribution")
    args = parser.parse_args()
    if not __debug__:
        parser.error("Assertions required")
    services = args.services.resolve(strict=True)
    # Only the archived 514c99c form may use the original contract.
    legacy_form = (
        services != DEFAULT_SERVICES.resolve()
        and hashlib.sha256((services / "panel/index.html").read_bytes()).hexdigest()
        == "f998e2d87f6eead2842ce3be004a27bef0cb1c4271b0c7fd2b9d793891f4dbde"
    )
    sys.path.insert(0, str(services))
    from directory_server import DirectoryHTTPServer
    from directory_store import DirectoryStore
    from managed_server import ManagedServer
    from operator_auth import OperatorAuth
    from panel_api import PanelRoutes
    from panel_commands import write_harbor
    sys.path.insert(0, str(services))
    for module in ("directory_server", "directory_store", "managed_server", "operator_auth", "panel_api"):
        if Path(sys.modules[module].__file__).resolve().parent != services:
            raise RuntimeError("Mixed service modules: " + module)
    with tempfile.TemporaryDirectory(prefix="vimp-panel-") as temp, sync_playwright() as runtime:
        root = Path(temp)
        config = root / "server.json"
        port = free_port()
        config.write_text(json.dumps({"host": "127.0.0.1", "port": port, "maxPlayers": 32}))
        store = DirectoryStore(root / "directory.sqlite")
        password = secrets.token_urlsafe(24)
        OperatorAuth(store).set_password("operator", password)
        OperatorAuth(store).set_password("reader", password, role="viewer")
        store.enroll("puerto", "Puerto", "127.0.0.1", port)
        assets = root / "resources"
        write_harbor(assets)
        key = root / "join.key"
        subprocess.run([sys.executable, services / "game_invite.py", "keygen", key], check=True)
        with ManagedServer(args.bin_dir, config, assets, key, store=store, entry="puerto") as managed:
            with DirectoryHTTPServer(("127.0.0.1", 0), store) as service:
                origin = f"http://127.0.0.1:{service.server_port}"
                service.panel = PanelRoutes(origin, store, managed)
                thread = threading.Thread(target=service.serve_forever, daemon=True)
                thread.start()
                try:
                    browser = runtime.chromium.launch(executable_path=args.browser, headless=True)
                    try:
                        page = browser.new_page(viewport={"width": 1360, "height": 900})
                        journey(page, origin, password, args.screenshot, args.bin_dir.resolve(), port, config, legacy_form=legacy_form)
                        fleet_journey(page, origin, password, service, config, args.bin_dir, port)
                    finally:
                        browser.close()
                finally:
                    service.shutdown()
                    thread.join(timeout=5)
    print("VIMP panel browser journey passed")


if __name__ == "__main__":
    main()
# ROCLIC
