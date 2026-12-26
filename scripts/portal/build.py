# ROCLIC
"""Build a portable static site from the original pages, docs and signed-off release hashes."""
import argparse
import json
import posixpath
import re
from html import escape
from pathlib import Path
from urllib.parse import urljoin, urlsplit, unquote
from bs4 import BeautifulSoup
from markdown_it import MarkdownIt

from content import GROUPS, MENU, links, sections
from release import BASE, VERSION, packages

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
WEB = ROOT / "website"
REPO = "https://github.com/ROCLIC/VIMP"
PUBLIC = "https://vimp-roclic.pages.dev"
GOOGLE_SITE_VERIFICATION = "ctY0OCglISgH5PsTkwddwy4-g1oRoXUbtYxfP19XRlE"
LEGACY = "https://roclic.github.io/VIMP/"
MD = MarkdownIt("commonmark", {"html": False}).enable(["table", "strikethrough"])
SOURCES = {p.stem: p for p in (ROOT / "docs").glob("*.md") if p.stem != "BLOCK_07_CHECKLIST"}
SOURCES.update({p.stem: p for p in ROOT.glob("*.md")})
SOURCES.update(ROLEPLAY=ROOT / "examples/roleplay/README.md", PORT=ROOT / "cmake/vcpkg-ports/README.md")


def soup(text):
    return BeautifulSoup(text, "html.parser")


def read(p):
    return p.read_text(encoding="utf-8-sig")


def slug(text):
    return re.sub(r"[^\w -]", "", text.strip().lower()).replace(" ", "-")


def route(key):
    return "documentacion/" + key.lower().replace("_", "-") + "/"


def path_of(p):
    return p.relative_to(ROOT).as_posix()


def plain(tag):
    return " ".join(tag.get_text(" ", strip=True).split())


GENERATED = set()


def write(out, name, value):
    dest = out / name
    GENERATED.add(dest)
    dest.parent.mkdir(exist_ok=True, parents=True)
    raw = value if isinstance(value, bytes) else value.encode("utf-8")
    if not dest.exists() or dest.read_bytes() != raw:
        dest.write_bytes(raw)


def localize(href, source):
    if href.startswith(PUBLIC + "/"):
        return href[len(PUBLIC):]
    if href.startswith(LEGACY):
        return "/" + href[len(LEGACY):]
    if href.startswith(BASE):
        return "/archivos/" + href[len(BASE):]
    if href == REPO + "/releases/tag/v" + VERSION + "-alpha":
        return "/novedades/"
    if href.startswith(REPO + "/blob/main/"):
        href = "/" + href[len(REPO + "/blob/main/"):]
        source = "README.md"
    u = urlsplit(href)
    if u.scheme or not u.path:
        return href
    target = posixpath.normpath(posixpath.join(posixpath.dirname(source), unquote(u.path))).lstrip("/")
    suffix = ("#" + u.fragment) if u.fragment else ""
    if target in PATHS:
        return "/" + PATHS[target] + suffix
    if target.startswith("website/"):
        return "/" + target[8:].removesuffix("index.html") + suffix
    if target.startswith("docs/validation/") and (ROOT / target).is_file() and Path(target).suffix in {".json", ".png", ".csv"}:
        return "/evidencia/" + target[len("docs/validation/"):] + suffix
    kind = "tree" if (ROOT / target).is_dir() else "blob"
    return f"{REPO}/{kind}/main/{target}" + suffix


def parse_doc(key):
    src = SOURCES[key]
    tree = soup(MD.render(read(src)))
    for el in tree.select("[href], [src]"):
        attr = "src" if el.has_attr("src") else "href"
        el[attr] = localize(el[attr], path_of(src))
    seen = set()
    for h in tree.select("h1,h2,h3,h4,h5,h6"):
        name = slug(plain(h))
        anchor = name
        n = 0
        while anchor in seen:
            n += 1
            anchor = f"{name}-{n}"
        h["id"] = anchor
        seen.add(anchor)
    for tag in tree.select("[style]"):
        del tag["style"]
    for table in tree.select("table"):
        table.wrap(tree.new_tag("div", attrs={"class": "tablebox", "tabindex": "0"}))
    title = plain(tree.h1) if tree.h1 else key
    for extra in tree.select("h1")[1:]:
        extra.name = "h2"
    if not tree.h1:
        tree.insert(0, soup(f"<h1>{escape(title)}</h1>"))
    return title, tree


def outline(doc):
    items = doc.select("h2[id],h3[id]")
    if not items:
        return ""
    refs = "".join(f'<a href="#{escape(t["id"])}">{escape(plain(t))}</a>' for t in items)
    return f'<details class="outline"><summary>En este artículo · {len(items)} apartados</summary>{refs}</details>'


def catalog(groups, titles, active=None):
    result = []
    for name, keys in groups.items():
        items = "".join(f'<a href="/{route(k)}"' + (' aria-current="page"' if k == active else '') +
                        f'>{escape(titles[k])}</a>' for k in keys)
        if active:
            result.append('<details' + (' open' if active in keys else '') +
                          f'><summary>{escape(name)}</summary>{items}</details>')
        else:
            result.append(f'<section><h2>{escape(name)}</h2><div class="guides">{items}</div></section>')
    return "".join(result)


def document(key, tree, titles, groups, order):
    i = order.index(key)
    prev = order[i - 1] if i else None
    after = order[i + 1] if i + 1 < len(order) else None

    def edge(target, caption):
        href = route(target) if target else "documentacion/"
        text = titles[target] if target else "Índice general"
        return f'<a href="/{href}">{caption}<strong>{escape(text)}</strong></a>'

    nav = catalog(groups, titles, key)
    summary = outline(tree)
    h = tree.h1.extract()
    return f"""<div class="wrap library"><aside class="shelf"><a class="eyebrow" href="/documentacion/">Documentación</a>
<button class="btn lookup" hidden>Buscar en las guías</button>{nav}</aside>
<article class="document article"><p class="eyebrow">VIMP · Referencia técnica</p>{h}
<p class="notice">Consulta el <a href="/documentacion/compatibility-matrix/">alcance por versión</a>.
La rama de desarrollo incluye cambios posteriores a la Alpha 0.1.10.</p>{summary}
<div class="prose">{tree}</div><nav class="pager" aria-label="Otros artículos">
{edge(prev,'← Anterior')}{edge(after,'Siguiente →')}</nav></article></div>"""


ORDER = [k for g in GROUPS.values() for k in g.split()]
PATHS = {path_of(p): route(k) for k, p in SOURCES.items()}


# ROCLIC
def build(out, origin):
    GENERATED.clear()
    groups = {name: keys.split() for name, keys in GROUPS.items()}
    order = ORDER.copy()
    for key in sorted(set(SOURCES) - set(order)):
        groups.setdefault("Más guías", []).append(key)
        order.append(key)
    docs = {k: parse_doc(k) for k in order}
    titles = {k: label for k, (label, _) in docs.items()}
    search, urls = [], []
    template = read(WEB / "desarrollo/index.html")
    nav = '<nav class="wrap portal-links" aria-label="Explorar VIMP">' + "".join(
        f'<a href="/{p}/">{label}</a>' for p, label in MENU.items()) + '</nav>'

    def publish(path, title, desc, body=None, original=None, kind="WebPage"):
        page = soup(original or template)
        if not path and origin == PUBLIC:
            page.head.append(page.new_tag("meta", attrs={
                "name": "google-site-verification", "content": GOOGLE_SITE_VERIFICATION
            }))
        if not original:
            page.main["class"] = ["extension"]
        if body is not None:
            page.main.clear()
            page.main.append(soup(body))
        current = origin + "/" + path
        if path != "404.html":
            urls.append(current)
        else:
            page.find("meta", attrs={"name": "robots"})["content"] = "noindex,follow"
        page.title.string = title
        for key, value in (("description", desc), ("og:description", desc), ("og:title", title),
                           ("og:url", current), ("og:image", origin + "/assets/bahia.webp"),
                           ("twitter:title", title), ("twitter:description", desc),
                           ("twitter:image", origin + "/assets/bahia.webp")):
            attr = "property" if key.startswith("og:") else "name"
            tag = page.find("meta", attrs={attr: key})
            if not tag:
                tag = page.new_tag("meta", attrs={attr: key})
                page.head.append(tag)
            tag["content"] = value
        page.select_one("link[rel=canonical]")["href"] = current
        schema = {"@context":"https://schema.org","@type":kind,"url":current,"name":title,
                  "description":desc,"inLanguage":"es","publisher":{"@type":"Organization","name":"ROCLIC"}}
        script = page.new_tag("script", type="application/ld+json")
        script.string = json.dumps(schema, ensure_ascii=False).replace("<", "\\u003c")
        page.head.append(script)
        page.head.append(page.new_tag("link", rel="stylesheet", href="/portal.css"))
        page.head.append(page.new_tag("script", attrs={"defer":"", "src":"/portal.js"}))
        base = "/" if original and not path else "/desarrollo/"
        if path == "puerto/":
            base = "/puerto/"
        for el in page.select("[href],[src]"):
            attr = "href" if el.has_attr("href") else "src"
            v = el[attr]
            if v.startswith("#"):
                continue
            if v.startswith("https://") and el.name != "link":
                el[attr] = localize(v, "README.md")
            elif not urlsplit(v).scheme and not v.startswith("/"):
                el[attr] = urljoin(base, v)
        for a in page.select("#menu a"):
            a.attrs.pop("aria-current", None)
            dest = {"Documentación":"/documentacion/", "Comunidad":"/comunidad/",
                    "Crear servidor":"/crear-servidor/"}.get(plain(a), a["href"])
            a["href"] = dest
            if dest == "/" + path or (dest == "/documentacion/" and path.startswith("documentacion/")):
                a["aria-current"] = "page"
        page.footer.insert(0, soup(nav))
        if not path:
            page.select_one(".paths a:last-child")["href"] = "/desarrolladores/"
            page.select_one("#hoja-de-ruta").insert_after(soup(
                '<section class="wrap explore"><p class="eyebrow">Explorar VIMP</p>' + links(MENU) + '</section>'))
        if path == "desarrollo/":
            page.select_one(".blocks").append(soup('''<li><h3>Optimización y diagnóstico</h3>
<p>La selección de entidades requiere menos trabajo por tick. El inspector compara las vistas de dos jugadores y el operador puede limitar el consumo de una máquina Lua al recargar un recurso.</p>
<a class="more" href="/documentacion/block-06-checklist/">104 de 104 requisitos · Ver pruebas →</a></li>'''))
            page.select_one("#guias").append(soup('<div class="actions"><a class="btn main" href="/documentacion/">Abrir toda la documentación</a></div>'))
        for a in page.select('a[href^="/documentacion/"]'):
            if a.string:
                a.string = str(a.string).replace(" ↗"," →")
        if path != '404.html':
            label = plain(page.main.h1)
            search.append([label, path, desc])
            for h in page.main.select("h2[id],h3[id],section[id] > h2"):
                anchor = h.get("id", h.parent.get("id"))
                nxt = h.find_next_sibling()
                if anchor:
                    search.append([label + " · " + plain(h), path + "#" + anchor, plain(nxt)[:360] if nxt else ""])
        target = path if path == "404.html" else path + "index.html"
        html = str(page).replace(LEGACY, origin + "/")
        if html.count("<!-- ROCLIC -->") == 2:
            html = html.replace("</main>", "<!-- ROCLIC -->\n</main>")
        write(out, target, html + "\n")

    for path in ("", "puerto/", "desarrollo/"):
        text = read(WEB / path / "index.html").replace("cinco bloques","seis bloques").replace(
            "Cinco bloques", "Seis bloques").replace("587 requisitos","691 requisitos")
        src = soup(text)
        title = plain(src.title) if path else "VIMP Roleplay | Servidores multijugador para GTA VI en PC · ROCLIC"
        publish(path, title, src.find("meta",attrs={"name":"description"})["content"],
                original=text, kind="WebSite" if not path else "WebPage")
    for path, (heading, desc, sections_html) in sections(ROOT).items():
        publish(path + "/", MENU[path] + " · VIMP Roleplay | ROCLIC", desc,
                f'<div class="wrap document"><p class="eyebrow">VIMP · {MENU[path]}</p><h1>{heading}</h1>'
                f'<p class="intro">{escape(desc)}</p>{sections_html}</div>')
    publish("documentacion/", "Documentación de VIMP · SDK, Lua y servidores | ROCLIC",
            "Instala VIMP, administra servidores y programa recursos Lua con las guías de ROCLIC, ejemplos copiables y referencias del protocolo.",
            '<div class="wrap document"><p class="eyebrow">Biblioteca de VIMP</p><h1>Documentación <em>técnica</em></h1>'
            '<p class="intro">Empieza por el puerto, crea tu primer recurso o consulta una función. Elige la guía según la versión que usas.</p>'
            '<button class="btn main lookup" hidden>Buscar en las guías</button>' + catalog(groups, titles) + '</div>',kind="CollectionPage")
    for key, (title, tree) in docs.items():
        paragraph = next((plain(p) for p in tree.select("p") if len(plain(p)) > 45), "Consulta los contratos y el estado de la implementación.")
        publish(route(key), title + " · VIMP | ROCLIC", (title + ". " + paragraph)[:165].rsplit(" ",1)[0] + "…",
                document(key, tree, titles, groups, order),kind="TechArticle")
    publish("404.html","Página no encontrada | VIMP","Regresa al inicio o busca en las guías de VIMP.",
            '<div class="wrap document"><p class="eyebrow">Error 404</p><h1>Ruta <em>no encontrada</em></h1><div class="actions"><a class="btn main" href="/">Inicio</a><a class="btn" href="/documentacion/">Documentación</a></div></div>')
    for f in list((WEB / "assets").iterdir()) + [WEB / "styles.css", WEB / "site.js"]:
        data = f.read_bytes()
        if f.name == "site.js":
            data = data.replace(b"cinco bloques", b"seis bloques").replace(
                b"results.append(link);", b"results.append(link); if (results.childElementCount >= 50) break;")
        write(out, f.relative_to(WEB), data)
    for file in (ROOT / "docs/validation").rglob("*"):
        if file.is_file() and file.suffix in {".json", ".png", ".csv"}:
            data = file.read_bytes()
            write(out, "evidencia/" + file.relative_to(ROOT / "docs/validation").as_posix(), data)
    for p in packages():
        write(out, "archivos/" + p.name, p.read_bytes())
    for name in ("portal.css","portal.js","_headers"):
        write(out, name, (HERE / name).read_bytes())
    write(out, "_redirects", read(HERE / "_redirects") + "".join(
        f"/{src} /{target} 301\n" for src, target in PATHS.items()))
    write(out,"buscar.json",json.dumps(search, ensure_ascii=False,separators=(",",":")))
    write(out,"robots.txt","User-agent: *\nAllow: /\nSitemap: " + origin + "/sitemap.xml\n")
    write(out,"sitemap.xml",'<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' +
          "".join("<url><loc>" + u + "</loc></url>\n" for u in urls) + "</urlset>\n")
    stale = [f for f in out.rglob("*") if f.is_file() and f not in GENERATED]
    if stale:
        raise RuntimeError(f"Unexpected files, choose a clean --out directory: {stale[:5]}")
    print(f"{len(urls)} URLs, {len(order)} articles, {len(search)} search entries: {out}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--origin", default=PUBLIC)
    parser.add_argument("--out", type=Path, default=ROOT / "dist" / "cloudflare")
    args = parser.parse_args()
    if not re.fullmatch(r"https://[A-Za-z0-9.-]+",args.origin):
        parser.error("Expected an HTTPS origin without a path")
    build(args.out.resolve(), args.origin)
# ROCLIC
