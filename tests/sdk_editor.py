# ROCLIC
import argparse
from pathlib import Path
import subprocess
import tempfile
from playwright.sync_api import expect, sync_playwright


def test_editor(tool, editor, browser):
    with tempfile.TemporaryDirectory() as folder, sync_playwright() as runtime:
        subprocess.run([tool, "init", folder, "sample", "paired"], check=True)
        root = Path(folder) / "sample"
        app = runtime.chromium.launch(executable_path=browser, headless=True)
        try:
            page = app.new_page()
            page.goto(editor.resolve().as_uri())
            page.set_input_files("#file", root / "main.lua")
            expect(page.locator("#status")).to_contain_text("abierto")
            source = page.locator("#source")
            assert "on_tick" in source.input_value()
            source.press("Control+End")
            source.press_sequentially("\nlocal v = world.spawn_v")
            expect(page.locator("#options")).to_contain_text("spawn_vehicle")
            source.press("Tab")
            source.press_sequentially("1, 2, 3")
            assert "world.spawn_vehicle(1, 2, 3)" in source.input_value()
            # ROCLIC
            page.select_option("#side", "cliente")
            source.fill("world.")
            expect(page.locator("#options")).to_be_empty()
            source.fill("world.spawn_vehicle")
            expect(page.locator("#hint")).to_contain_text("Disponible en servidor")
            expect(page.locator("#hint")).to_contain_text("check-client")
            (root / "client.lua").write_text("function on_start() world.spawn_vehicle(1,2,3) end")
            invalid = subprocess.run([tool, "check-client", folder], capture_output=True, timeout=10)
            assert invalid.returncode != 0 and b"world" in invalid.stdout + invalid.stderr
            source.fill("function on_tick(dt)\n    console.in")
            source.press("Control+Space")
            source.press("Tab")
            source.press_sequentially('"hello"')
            source.press("End")
            source.press_sequentially("\nend")
            with page.expect_download() as copy:
                page.click("#save")
            downloaded = Path(folder) / "edited.lua"
            copy.value.save_as(downloaded)
            assert 'console.info("hello")' in downloaded.read_text(encoding="utf8")
            (root / "client.lua").write_bytes(downloaded.read_bytes())
            subprocess.run([tool, "check-client", folder], check=True)
        finally:
            app.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--editor", type=Path, required=True)
    parser.add_argument("--browser", type=Path)
    args = parser.parse_args()
    test_editor(args.tool, args.editor, args.browser)
# ROCLIC
