# ROCLIC
"""Check the output tree and exercise the deployed portal in Chromium."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from functools import partial
from hashlib import sha256
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
from threading import Thread
import time
from urllib.error import HTTPError
from urllib.parse import urljoin, urlsplit, unquote
from urllib.request import Request, urlopen
import xml.etree.ElementTree as ET

from bs4 import BeautifulSoup
from playwright.sync_api import sync_playwright, expect

from build import GOOGLE_SITE_VERIFICATION, PUBLIC

ROOT = Path(__file__).resolve().parents[2]


def check_tree(folder, origin):
    pages, ids, titles, links = {}, {}, set(), []
    for path in folder.rglob("*.html"):
        url = "/" + path.relative_to(folder).as_posix().removesuffix("index.html")
        tree = BeautifulSoup(path.read_text(encoding="utf8"), "html.parser")
        assert tree.title.string not in titles and len(tree.select("h1")) == 1, url
        if origin == PUBLIC:
            tags = tree.head.select('meta[name="google-site-verification"]')
            assert sum(tag.get("content") == GOOGLE_SITE_VERIFICATION for tag in tags) == int(url == "/"), url
        titles.add(tree.title.string)
        assert tree.select_one("link[rel=canonical]")["href"] == origin + url, url
        assert tree.select_one('meta[name="description"]')["content"], url
        assert tree.select_one('meta[name="twitter:card"]') and tree.select_one('meta[property="og:image"]'), url
        assert json.loads(tree.select_one('script[type="application/ld+json"]').string)["url"] == origin + url
        ids[url] = [t["id"] for t in tree.select("[id]")]
        assert len(set(ids[url])) == len(ids[url]), url
        pages[url] = path
        for a in tree.select("[href],[src]"):
            links.append(urljoin(url, a.get("href", a.get("src"))))
    pages.pop("/404.html")
    urls = [n.text for n in ET.parse(folder / "sitemap.xml").iterfind(".//{*}loc")]
    assert sorted(urls) == sorted(origin + p for p in pages)
    assert origin + "/sitemap.xml" in (folder / "robots.txt").read_text()
    for _, path, _ in json.loads((folder / "buscar.json").read_text(encoding="utf8")):
        links.append("/" + path)
    checks = 0
    for link in links:
        u = urlsplit(link)
        if u.scheme or u.netloc:
            continue
        path = unquote(u.path)
        assert path in pages or (folder / path.lstrip("/")).is_file(), link
        assert not u.fragment or unquote(u.fragment) in ids.get(path, []), link
        checks += 1
    print(len(pages), "pages,", checks, "internal links and search targets OK", flush=True)
    return pages


def request(url, timeout):
    return urlopen(Request(url, headers={"User-Agent": "VIMP-Portal-Check/1.0 (+https://github.com/ROCLIC/VIMP)"}),
                   timeout=timeout)


def check_live(folder, origin, pages):
    paths = dict(pages)
    for p in folder.rglob("*"):
        if p.is_file() and p.suffix != ".html" and not p.name.startswith("_"):
            paths["/" + p.relative_to(folder).as_posix()] = p

    def verify(path):
        for attempt in range(3):
            try:
                with request(origin + path, timeout=40) as r:
                    assert r.status == 200 and r.url == origin + path, r.url
                    assert r.headers.get("X-Content-Type-Options") == "nosniff", path
                    data = r.read()
                    assert sha256(data).digest() == sha256(paths[path].read_bytes()).digest(), path
                return
            except (OSError, AssertionError):
                if attempt == 2:
                    print("Failed URL", path, flush=True)
                    raise
                time.sleep(2 + attempt)
    with ThreadPoolExecutor(max_workers=6) as pool:
        list(pool.map(verify, paths))
    for path, dest in (("/VIMP/", "/"), ("/VIMP/puerto/", "/puerto/"), ("/docs/SDK.md", "/documentacion/sdk/")):
        with request(origin + path, timeout=20) as r:
            assert r.url == origin + dest, (path, r.url)
    try:
        request(origin + "/missing-vimp-page/", timeout=20)
        raise AssertionError("Missing page did not return 404")
    except HTTPError as e:
        assert e.code == 404 and b"no encontrada" in e.read(), e
    print(len(paths), "remote files match SHA-256, redirects and 404 OK", flush=True)


class Handler(SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


# ROCLIC
def browser_tests(origin, pages):
    server = ThreadingHTTPServer(("127.0.0.1", 0), partial(Handler, directory=str(ROOT / "website")))
    Thread(target=server.serve_forever, daemon=True).start()
    original = f"http://127.0.0.1:{server.server_port}/"
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=os.getenv("VIMP_BROWSER") or None)
        page = browser.new_page(reduced_motion="reduce", permissions=["clipboard-write", "clipboard-read"])
        page.set_default_timeout(10000)
        errors = []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.on("console", lambda m: errors.append(m.text) if m.type == "error" else None)

        def hero(url):
            page.goto(url)
            page.evaluate("document.fonts.ready")
            page.locator(".art").evaluate("img => img.decode()")
            return page.locator(".hero").screenshot(animations="disabled")

        for width in [1440, 390]:
            page.set_viewport_size({"width": width, "height": 900})
            assert hero(original) == hero(origin + "/"), f"Hero differs at {width}"
            print("Original hero matches at", width, flush=True)
        server.shutdown()
        page.locator(".toggle").click()
        page.locator('#menu a[href="/documentacion/"]').click()
        page.locator(".lookup").click()
        page.locator("dialog input").fill("native.call")
        page.locator('.results a[href*="/lua-api/"]').first.click()
        expect(page.locator("article h1")).to_be_visible()
        page.locator(".outline summary").click()
        page.locator(".outline a").first.click()
        page.locator(".copy").first.click()
        expect(page.locator(".copy").first).to_have_text("Copiado")
        page.locator(".pager a").last.click()
        expect(page.locator(".pager")).to_be_attached()
        page.goto(origin + "/servidores/")
        fixture = {"id":"test","name":"<b>local</b>","host":"127.0.0.1","port":30120,"online":True,
                   "players":1,"capacity":2,"language":"es","category":"rp"}

        def upload(value):
            page.locator("#import").set_input_files({"name":"test.json", "mimeType":"application/json",
                "buffer":json.dumps({"servers":[value]}).encode()})
        upload(fixture)
        expect(page.locator("#listings h3")).to_have_text(fixture["name"])
        expect(page.locator("#listings b")).to_have_count(0)
        page.locator("#query").fill("missing")
        expect(page.locator("#listings article")).to_have_count(0)
        page.locator("#query").fill("local")
        for field, value in (("slots","open"), ("language","es"), ("category","rp")):
            page.locator("#" + field).select_option(value)
        expect(page.locator("#listings code")).to_have_text("127.0.0.1:30120")
        upload(dict(fixture, players=3))
        expect(page.locator("#directory-status")).to_contain_text("No se pudo")
        expect(page.locator("#listings article")).to_have_count(0)
        page.goto(origin + "/")
        page.locator('[aria-controls="admin"]').click()
        expect(page.locator("#admin")).to_be_visible()
        page.locator("#admin img").evaluate("img => {img.loading='eager'; return img.decode()}")
        page.locator(".media summary").click()
        expect(page.locator(".media iframe")).to_have_count(1)
        page.locator(".media summary").click()
        expect(page.locator(".media iframe")).to_have_count(0)
        for path in pages:
            page.goto(origin + path)
            page.evaluate("document.fonts.ready")
            page.evaluate("Promise.all(Array.from(document.images, i => {i.loading='eager';return i.decode()}))")
            if page.evaluate("document.documentElement.scrollWidth > innerWidth"):
                errors.append("Overflow " + path)
        assert not errors, errors[:12]
        browser.close()
        print("Chromium navigation, copy, search, filters, invalid data, images and mobile widths OK")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--origin", default="https://vimp-roclic.pages.dev")
    parser.add_argument("--out", type=Path, default=ROOT / "dist/cloudflare")
    parser.add_argument("--live", action="store_true")
    parser.add_argument("--browser", action="store_true")
    args = parser.parse_args()
    result = check_tree(args.out, args.origin)
    if args.live:
        check_live(args.out, args.origin, result)
    if args.browser:
        browser_tests(args.origin, result)
# ROCLIC
