#!/usr/bin/env python3
"""Animated picture of the board for the READMEs: doc/img/main-board-3d.webp

Films one turn of doc/3d/main-board.html (run build.mjs first) in a headless
Chromium. Needs: pip install playwright pillow && playwright install chromium
"""
import io
from pathlib import Path

from PIL import Image, ImageChops
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]
STEPS = 48
WIDTH = 720

with sync_playwright() as p:
    browser = p.chromium.launch(args=["--use-angle=swiftshader", "--enable-unsafe-swiftshader",
                                      "--ignore-gpu-blocklist"])
    page = browser.new_page(viewport={"width": 800, "height": 700}, locale="en-US")
    page.goto((ROOT / "doc/3d/main-board.html").as_uri())
    page.wait_for_function("window.ready", timeout=90000)
    page.add_style_tag(content="#zoom { display: none }")
    frames = []
    for k in range(STEPS):
        page.evaluate(f"turn({k / STEPS})")
        shot = page.locator("#v").screenshot(timeout=120000)
        frames.append(Image.open(io.BytesIO(shot)).convert("RGB"))
    browser.close()

# Same crop for every frame: the height the board takes over the whole turn
back = Image.new("RGB", frames[0].size, frames[0].getpixel((2, 2)))
boxes = [ImageChops.difference(f, back).convert("L").point(lambda v: 255 * (v > 24)).getbbox() for f in frames]
w, h = frames[0].size
top, low = max(0, min(b[1] for b in boxes) - 15), min(h, max(b[3] for b in boxes) + 15)
frames = [f.crop((0, top, w, low)).resize((WIDTH, (low - top) * WIDTH // w), Image.LANCZOS) for f in frames]
out = ROOT / "doc/img/main-board-3d.webp"
frames[0].save(out, save_all=True, append_images=frames[1:], duration=110, loop=0, quality=75, method=4)
print(out.relative_to(ROOT), frames[0].size, out.stat().st_size // 1024, "KB", "left/right", min(b[0] for b in boxes), w - max(b[2] for b in boxes))
