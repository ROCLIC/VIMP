# ROCLIC
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "sdk"))
from nui_preview import preview


def run_page(browser, root, url):
    result = subprocess.run(
        [browser, "--headless", "--no-first-run", "--disable-background-networking",
         "--user-data-dir=" + str(root / "profile"), "--virtual-time-budget=3000",
         "--dump-dom", url], capture_output=True, encoding="utf8", errors="replace",
        timeout=25, check=True)
    return result.stdout


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", required=True)
    parser.add_argument("--browser", required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-bridge-") as temp:
        root = Path(temp)
        folder = root / "dock"
        folder.mkdir()
        manifest = dict(name="dock", clientScript="main.lua", uiPage="index.html",
                        files=["index.html", "app.js"])
        (folder / "resource.json").write_text(json.dumps(manifest))
        (folder / "main.lua").write_text("""
            nui.listen("open")
            nui.listen("echo")
            nui.listen("fail")
            nui.listen("empty")
            local count = 0
            function on_nui_message(owner, topic, value)
                if topic == "fail" then
                    nui.send("discard", true)
                    missing()
                end
                if topic == "empty" then return nil end
                if topic == "echo" then
                    count = count + 1
                    nui.send("order", count)
                    nui.send("echo", value)
                    return value
                end
                return owner .. "/" .. value
            end
        """)
        (folder / "index.html").write_text(
            '<!doctype html><body><main>Waiting</main><script src="_vimp/bridge.js"></script>'
            '<script src="app.js"></script></body>')
        (folder / "app.js").write_text("""
            async function run() {
                const reply = await vimp.request("open","badge")
                if (reply.owner !== "dock" || reply.value !== "dock/badge") throw Error("owner")
                const values = [false, 32.5, "cargo", true]
                const replies = await Promise.all(values.map(v => vimp.request("echo", v)))
                replies.forEach((r,i) => {
                    if (r.id !== i+2 || r.owner !== "dock" || r.value !== values[i] ||
                        JSON.stringify(r.messages) !== JSON.stringify([["order",i+1],["echo",values[i]]]))
                        throw Error("order or type")
                })
                for (const [topic, reason] of [["unknown","topic_denied"], ["empty","no_result"],
                                              ["fail","callback_failed"]]) {
                    const failed = await vimp.request(topic, true)
                    if (failed.error !== reason || failed.messages.length) throw Error(topic)
                }
                const recovered = await vimp.request("open","again")
                if (recovered.value !== "dock/again" || recovered.messages.length) throw Error("recovery")
                document.body.dataset.result = "passed"
            }
            run().catch(e => document.body.dataset.error = e.message)
        """)
        with preview(args.tool, folder, bridge=True) as url:
            page = run_page(args.browser, root, url)
            assert 'data-result="passed"' in page, page
    print("VIMP NUI bridge passed")


if __name__ == "__main__":
    main()
# ROCLIC
