# ROCLIC
import argparse
from http.client import HTTPConnection
import select
import json
from pathlib import Path
import subprocess
import sys
from urllib.request import Request, urlopen
from urllib.parse import urljoin, urlsplit
from urllib.error import HTTPError
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "sdk"))
from nui_preview import PreviewSession, preview


def post(url, message, origin="null"):
    request = Request(urljoin(url, "_vimp/exchange"), data=json.dumps(message).encode(),
                      headers={"Origin": origin, "Content-Type": "text/plain"})
    with urlopen(request, timeout=4) as response:
        return json.load(response)


def rejected(url, code):
    try:
        urlopen(url, timeout=3)
    except HTTPError as error:
        assert error.code == code
    else:
        raise AssertionError("Unexpected access")

def fragmented_rejection(url):
    endpoint = urlsplit(urljoin(url, "_vimp/exchange"))
    body = b'[1,"echo","blocked"]'
    conn = HTTPConnection(endpoint.hostname, endpoint.port, timeout=4)
    try:
        conn.putrequest("POST", endpoint.path)
        conn.putheader("Origin", "https://foreign.invalid")
        conn.putheader("Content-Type", "text/plain")
        conn.putheader("Content-Length", str(len(body)))
        conn.endheaders(body[:1])
        # A premature close loses the rejection on Windows when the final bytes arrive.
        assert not select.select([conn.sock], [], [], 0.05)[0], "Reply before bounded body drained"
        conn.send(body[1:])
        with conn.getresponse() as response:
            assert response.status == 403
            assert response.getheader("Access-Control-Allow-Origin") is None
            assert len(response.read()) == int(response.getheader("Content-Length"))
    finally:
        conn.close()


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
                        files=["index.html", "app.js"], uiTopics=["open","echo","fail","empty","unknown"])
        (folder / "resource.json").write_text(json.dumps(manifest))
        (folder / "main.lua").write_text("""
            nui.listen("open")
            nui.listen("echo")
            nui.listen("fail")
            nui.listen("private")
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
            '<button id="origin">Menu</button><section id="one"><button>A</button><output data-output></output></section>'
            '<section id="two"><input></section><script src="_vimp/windows.js"></script>'
            '<script src="app.js"></script></body>')
        (folder / "app.js").write_text("""
            async function run() {
                const w = window.vimpWindows
                const a = document.querySelector("#one"), b = document.querySelector("#two")
                const menu = document.querySelector("#origin")
                menu.focus()
                if (!w.register("a",a) || !w.register("b",b) || w.focus("missing")) throw Error("register")
                if (!w.focus("a") || !a.contains(document.activeElement)) throw Error("acquire")
                if (!w.focus("b") || !b.contains(document.activeElement) || !a.inert) throw Error("transfer")
                if (!w.close("b") || !a.contains(document.activeElement)) throw Error("previous")
                if (!w.close("a") || document.activeElement !== menu) throw Error("restore")
                if (!a.hidden || !w.open("a") || a.hidden || w.current() !== "a") throw Error("open")
                if (!w.update("a","<b>ok</b>") || a.querySelector("b") ||
                    a.querySelector("output").textContent !== "<b>ok</b>") throw Error("update")
                if (!w.close("a") || !a.hidden || w.update("a","bad")) throw Error("close")
                w.open("a")
                w.suspend()
                if (!a.hidden || w.current() || w.focus("b") || w.update("a","bad")) throw Error("suspend")
                w.resume()
                if (a.hidden || w.current() !== "a") throw Error("resume")
                w.dispose()
                if (!a.hidden || w.open("a")) throw Error("dispose")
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
                const denied = await vimp.request("private",true)
                if (denied.error !== "topic_denied") throw Error("private")
                const native = await vimp.request("world",true)
                if (native.error !== "topic_denied") throw Error("privilege")
                const recovered = await vimp.request("open","again")
                if (recovered.value !== "dock/again" || recovered.messages.length) throw Error("recovery")
                document.body.dataset.result = "passed"
            }
            run().catch(e => document.body.dataset.error = e.message)
        """)
        with preview(args.tool, folder, bridge=True) as url:
            page = run_page(args.browser, root, url)
            assert 'data-result="passed"' in page, page
        cli = [sys.executable, "-B", str(Path(__file__).resolve().parents[1] / "sdk/nui_preview.py"),
               "--tool", args.tool, folder]
        info = json.loads(subprocess.check_output([*cli, "--inspect"], timeout=10))
        assert info["page"] == "index.html" and set(info["files"]) == {"index.html", "app.js"}
        assert info["files"]["app.js"]["bytes"] == (folder / "app.js").stat().st_size
        probe = subprocess.run([*cli, "--bridge", "--test", args.browser, "--trace"],
                               timeout=35, check=True, capture_output=True, text=True)
        traces = [json.loads(line) for line in probe.stderr.splitlines() if line.startswith("{")]
        assert [t["id"] for t in traces] == list(range(1, 12)), traces
        assert traces[7] == dict(resource="dock", id=8, status="callback_failed", messages=0)
        assert traces[-1]["status"] == "ok" and "cargo" not in probe.stderr
        other = root / "badge"
        other.mkdir()
        (other / "resource.json").write_text(json.dumps(dict(manifest, name="badge")))
        for name in ("index.html", "app.js", "main.lua"):
            (other / name).write_bytes((folder / name).read_bytes())
        with preview(args.tool, folder, bridge=True) as a, preview(args.tool, other, bridge=True) as b:
            assert urlsplit(a).netloc != urlsplit(b).netloc
            rejected(urljoin(a, urlsplit(b).path), 404)
            rejected(Request(urljoin(a, "app.js"), headers={"Sec-Fetch-Dest":"document"}), 404)
            rejected(Request(a, headers={"Host":"foreign.invalid"}), 404)
            fragmented_rejection(a)
            for origin in ("https://foreign.invalid", urlsplit(b).netloc, ""):
                try:
                    post(a, [1, "echo", "blocked"], origin)
                except HTTPError as error:
                    assert error.code == 403
                else:
                    raise AssertionError("Unexpected message origin")
            assert post(a, [2, "echo", "early"])["error"] == "invalid_message"
            assert post(a, [1, "echo", "first"])["messages"][0] == ["order", 1]
            assert post(a, [2, "echo", "second"])["messages"][0] == ["order", 2]
            reply = post(b, [1, "echo", "third"])
            assert reply["owner"] == "badge" and reply["messages"] == [["order", 1], ["echo", "third"]]
        with PreviewSession(args.tool, folder) as session:
            old = session.url
            assert post(old, [1, "echo", 1])["messages"][0][1] == 1
            script = folder / "main.lua"
            original = script.read_text()
            script.write_text("function invalid(")
            try:
                session.reload()
            except (ValueError, subprocess.CalledProcessError):
                pass
            else:
                raise AssertionError("Accepted a broken refresh")
            endpoint = urlsplit(urljoin(old, "_vimp/exchange"))
            pending = HTTPConnection(endpoint.hostname, endpoint.port, timeout=4)
            pending.putrequest("POST", endpoint.path)
            pending.putheader("Origin", "null")
            pending.putheader("Content-Type", "text/plain")
            body = b'[3,"echo","late"]'
            pending.putheader("Content-Length", str(len(body)))
            pending.endheaders(body[:1])
            # The second exchange confirms the earlier TCP connection has been accepted.
            assert session.url == old and post(old, [2, "echo", 1])["messages"][0][1] == 2
            script.write_text(original.replace("count = count + 1", "count = count + 10"))
            (folder / "index.html").write_text("<main>New layout</main>")
            try:
                new = session.reload()
                pending.send(body[1:])
                with pending.getresponse() as reply:
                    assert reply.status == 410 and reply.getheader("Access-Control-Allow-Origin") is None
                    reply.read()
            finally:
                pending.close()
            assert urlsplit(new).netloc != urlsplit(old).netloc
            with urlopen(new, timeout=4) as response:
                assert b"New layout" in response.read()
            assert post(new, [1, "echo", 1])["messages"][0][1] == 10
            rejected(urljoin(new, urlsplit(old).path), 404)
    print("VIMP NUI bridge passed")


if __name__ == "__main__":
    main()
# ROCLIC
