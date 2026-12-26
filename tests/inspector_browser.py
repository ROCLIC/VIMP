# ROCLIC
"""Exercise the full live viewer against two loopback players and a measured network."""
import argparse
from http.client import HTTPConnection
from urllib.parse import urlsplit
from pathlib import Path

from playwright.sync_api import sync_playwright
from inspector import laboratory


def check_framing(url):
    address = urlsplit(url)
    body = b'{"lag":0,"loss":0}'
    size = str(len(body))
    for headers in ({"Content-Length": size, "Transfer-Encoding": "chunked"},
                    {"Content-Length": size, "content-length": size},
                    {"Content-Length": "+" + size}, {"Content-Length": "129"}):
        client = HTTPConnection(address.netloc, timeout=3)
        try:
            client.request("POST", address.path + "measure", body, {"Origin": "http://" + address.netloc, **headers})
            assert client.getresponse().status == 400
        finally:
            client.close()


def verify(binary, browser):
    with laboratory(binary) as url, sync_playwright() as driver:
        check_framing(url)
        chromium = driver.chromium.launch(executable_path=browser)
        page = chromium.new_page()
        errors = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.set_default_timeout(18000)
        page.goto(url)
        page.locator("#traffic tr").nth(1).wait_for()
        assert page.locator("#traffic tr").count() == 2
        page.select_option("#player", "1")
        page.select_option("#entity", index=1)
        assert "fuera de vista" in page.inner_text("#position")
        page.select_option("#entity", index=0)
        page.locator('#position[data-visible="false"]').wait_for()
        page.locator('#position[data-visible="true"]').wait_for()
        page.click("#capture")
        page.locator('#position[data-visible="false"]').wait_for()
        assert "fuera de vista" in page.inner_text("#position")
        page.click("#capture")
        assert "#" in page.inner_text("#difference") and "→" in page.inner_text("#difference")
        second = page.inner_text("#snapshot")
        page.select_option("#snapshots", index=1)
        assert second and second != page.inner_text("#snapshot")
        # ROCLIC
        for i, (lag, loss) in enumerate([(0, 0), (35, 5)], start=1):
            page.fill("#lag", str(lag))
            page.fill("#loss", str(loss))
            page.click("#run")
            page.locator("meter").nth(i-1).wait_for()
            assert page.locator("meter").first.evaluate("bar => bar.value") >= lag * 2
            row = page.locator("#history p").first.inner_text()
            assert row.startswith(f"{lag} ms / {loss} %") and ("· 0 de " in row) == (loss == 0)
            print(row)
        a, b = page.evaluate("sample.players")
        assert a["id"] != b["id"] and a["pongs"] > b["pongs"]
        assert a["messages"] > b["messages"] > 0 and a["bytes"] > b["bytes"] > 0
        assert all(p["up"] > 0 and p["down"] > 0 for p in [a, b])
        print(a, b)
        assert page.request.post(url + "measure", data={"lag": 0, "loss": 0}).status == 403
        assert page.request.post(url + "measure", headers={"Origin": url.rsplit("/", 2)[0]},
                                 data={"lag": 101, "loss": 0}).status == 400
        assert not errors, errors
        chromium.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--browser")
    args = parser.parse_args()
    verify(args.bin_dir.resolve(), args.browser)
# ROCLIC
