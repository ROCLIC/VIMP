# ROCLIC
"""Compile the optional SDK example and render it using the actual VIMP preview."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile

SDK = Path(__file__).resolve().parents[1] / "sdk"
sys.path.insert(0, str(SDK))
from nui_preview import preview


def render(args, root, variant, compiled, libraries):
    folder = root / variant
    folder.mkdir()
    (folder / "client.lua").write_text("ready=true")
    for name, path in libraries.items():
        (folder / name).write_bytes(path.read_bytes())
    (folder / "app.js").write_bytes(compiled.read_bytes())
    (folder / "verify.js").write_text(
        "const b=document.querySelector('#counter button');"
        "if(b && b.textContent.endsWith('0')) { b.click(); b.click(); }")
    scripts = [*libraries, "app.js", "verify.js"]
    html = '<!doctype html><meta charset="utf-8"><main id="counter" data-variant="' + variant + '"></main>'
    html += "".join(f'<script src="{name}"></script>' for name in scripts)
    (folder / "index.html").write_text(html)
    manifest = dict(name=variant, clientScript="client.lua", uiPage="index.html",
                    files=["index.html", *scripts])
    (folder / "resource.json").write_text(json.dumps(manifest))
    with preview(args.tool, folder) as url:
        result = subprocess.run(
            [args.browser, "--headless", "--no-first-run", "--disable-background-networking",
             "--user-data-dir=" + str(root / ("profile-" + variant)), "--dump-dom", url],
            capture_output=True, encoding="utf8", errors="replace", timeout=25, check=True)
        assert ">VIMP · 2</button>" in result.stdout, result.stdout


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", required=True)
    parser.add_argument("--browser", required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-types-") as temp:
        root = Path(temp)
        compiled = root / "counter.js"
        subprocess.run(["node", SDK / "nui/node_modules/typescript/bin/tsc",
                        SDK / "nui/counter.ts", "--strict", "--noEmitOnError",
                        "--target", "ES2020", "--module", "none", "--outFile", compiled],
                       check=True, timeout=30)
        render(args, root, "plain", compiled, {})
        modules = SDK / "nui/node_modules"
        subprocess.run(["node", modules / "typescript/bin/tsc", SDK / "nui/counter.ts",
                        SDK / "nui/react-counter.ts", "--strict", "--noEmitOnError",
                        "--target", "ES2020", "--module", "none", "--outFile", compiled],
                       check=True, timeout=30)
        render(args, root, "react", compiled, {
            "react.js": modules / "react/umd/react.production.min.js",
            "dom.js": modules / "react-dom/umd/react-dom.production.min.js",
        })
        print("VIMP TypeScript counter passed")


if __name__ == "__main__":
    main()
# ROCLIC
