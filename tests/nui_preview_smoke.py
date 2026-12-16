# ROCLIC
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile
from urllib.error import HTTPError
from urllib.request import urlopen

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "sdk"))
from nui_preview import preview


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", required=True)
    parser.add_argument("--browser", required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-nui-") as temp:
        root = Path(temp)
        src = root / "badge"
        (src / "ui").mkdir(parents=True)
        manifest = src / "fxmanifest.lua"
        manifest.write_text("client_script 'main.lua'\nfiles {'ui/home.html','ui/app.js','ui/site.css'}\n"
                            "ui_page 'ui/home.html'")
        (src / "main.lua").write_text("started = true")
        (src / "private.txt").write_text("hidden")
        (src / "ui/home.html").write_text(
            '<!doctype html><link rel="stylesheet" href="site.css"><body><main><button id="action">VIMP</button></main><script src="app.js"></script></body>')
        (src / "ui/site.css").write_text("#action{width:180px;color:rgb(12, 42, 64)}")
        (src / "ui/app.js").write_text(
            "const button = document.querySelector('main button'); "
            "if (button.textContent === 'VIMP' && button.getBoundingClientRect().width > 0) "
            "document.body.dataset.rendered = 'yes'; "
            "const style = getComputedStyle(button); "
            "if (style.color === 'rgb(12, 42, 64)' && style.width === '180px') "
            "document.body.dataset.styled = 'yes'; "
            "button.addEventListener('click', () => button.textContent = 'Listo'); "
            "button.click(); "
            "try { localStorage.getItem('test') } catch (e) { "
            "if (e.name === 'SecurityError') document.body.dataset.ready = 'isolated'; }")
        dest = root / "out"
        subprocess.run([args.tool, "migrate", manifest, dest], check=True, timeout=8)
        # ROCLIC
        with preview(args.tool, dest / "badge") as url:
            with urlopen(url, timeout=3) as response:
                assert "sandbox allow-scripts" in response.headers["Content-Security-Policy"]
            for path in (url.rsplit("/", 2)[0] + "/private.txt", url + "/../main.lua"):
                try:
                    urlopen(path, timeout=3)
                except HTTPError as exc:
                    assert exc.code == 404
                else:
                    raise AssertionError("Undeclared file was served")
            page = subprocess.run(
                [args.browser, "--headless", "--no-first-run", "--disable-background-networking",
                 "--user-data-dir=" + str(root / "profile"), "--dump-dom", url],
                capture_output=True, text=True, timeout=25, check=True)
            assert 'data-styled="yes"' in page.stdout, page.stdout
            assert '>Listo</button>' in page.stdout, page.stdout
            assert 'data-rendered="yes"' in page.stdout, page.stdout
            assert 'data-ready="isolated"' in page.stdout, (page.stdout, page.stderr[-600:])
    print("VIMP interface loaded in isolated browser context")


if __name__ == "__main__":
    main()
# ROCLIC
