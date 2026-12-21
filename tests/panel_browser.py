# ROCLIC
"""End-to-end operations on a disposable VIMP instance through the web panel."""
import argparse
import json
from pathlib import Path
import secrets
import socket
import sys
import tempfile
import threading

from playwright.sync_api import expect, sync_playwright

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "services"))
from directory_server import DirectoryHTTPServer
from directory_store import DirectoryStore
from managed_server import ManagedServer
from operator_auth import OperatorAuth
from panel_api import PanelRoutes


def free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def journey(page, origin, password, screenshot):
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.goto(origin + "/panel")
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
    if screenshot:
        page.screenshot(path=screenshot)
    page.set_viewport_size({"width": 390, "height": 844})
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    page.set_viewport_size({"width": 1360, "height": 900})
    page.click("#stop-server")
    page.click("#confirm-action")
    expect(page.locator("#summary-state")).to_have_text("Detenido", timeout=15000)
    expect(page.locator("#summary-load")).to_have_text("—")
    expect(page.locator("#online-count")).to_have_text("0")
    page.click("#logout")
    expect(page.locator("#login")).to_be_visible()
    assert not errors, errors


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--browser", type=Path, required=True)
    parser.add_argument("--screenshot", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-panel-") as temp, sync_playwright() as runtime:
        root = Path(temp)
        config = root / "server.json"
        port = free_port()
        config.write_text(json.dumps({"host": "127.0.0.1", "port": port, "maxPlayers": 32}))
        store = DirectoryStore(root / "directory.sqlite")
        password = secrets.token_urlsafe(24)
        OperatorAuth(store).set_password("operator", password)
        store.enroll("puerto", "Puerto", "127.0.0.1", port)
        with ManagedServer(args.bin_dir, config, store=store, entry="puerto") as managed:
            with DirectoryHTTPServer(("127.0.0.1", 0), store) as service:
                origin = f"http://127.0.0.1:{service.server_port}"
                service.panel = PanelRoutes(origin, store, managed)
                thread = threading.Thread(target=service.serve_forever, daemon=True)
                thread.start()
                try:
                    browser = runtime.chromium.launch(executable_path=args.browser, headless=True)
                    try:
                        page = browser.new_page(viewport={"width": 1360, "height": 900})
                        journey(page, origin, password, args.screenshot)
                    finally:
                        browser.close()
                finally:
                    service.shutdown()
                    thread.join(timeout=5)
    print("VIMP panel browser journey passed")


if __name__ == "__main__":
    main()
# ROCLIC
