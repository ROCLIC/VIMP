# ROCLIC
import argparse
from pathlib import Path
import sys
import tempfile

from nui_bridge_smoke import run_page
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "sdk"))
from nui_preview import preview


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", required=True)
    parser.add_argument("--browser", required=True)
    args = parser.parse_args()
    terminal = Path(__file__).resolve().parents[1] / "examples/nui/terminal"
    # ROCLIC
    with tempfile.TemporaryDirectory(prefix="vimp-demo-") as tmp:
        with preview(args.tool, terminal, bridge=True) as url:
            page = run_page(args.browser, Path(tmp), url + "#test")
            for name in ["result", "status", "inventory", "hud", "phone", "admin", "characters", "garage", "bank"]:
                assert f'data-{name}="passed"' in page, page
    print("VIMP NUI terminal passed")


if __name__ == "__main__":
    main()
# ROCLIC
