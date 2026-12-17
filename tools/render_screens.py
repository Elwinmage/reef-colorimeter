#!/usr/bin/env python3
"""Pictures of what the small screen shows, for the documentation.

Same texts, font and positions as ReefColorimeter::draw(); ESPHome draws the
glyphs a little differently, the layout is the same.

    python3 tools/render_screens.py        -> docs/img/screen-096.png, screen-091.png
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT = str(ROOT / "esphome" / "fonts" / "DejaVuSans-Bold.ttf")
SMALL, BIG = ImageFont.truetype(FONT, 10), ImageFont.truetype(FONT, 22)

# header, big, line, footer, side1, side2, alert: what colorcore::Ui::screen() gives in each situation
SCREENS = [
    ("Choice of the test", ("TEST 1/4", "AUTO", "by colour", "", "by colour", "", False)),
    ("Two reactions running", ("TEST 2/4", "NO3", "8:12 left", "NO3 8:12 +1", "8:12 left", "NO3 8:12 +1", False)),
    ("A vial is ready", ("TEST 2/4", "NO3", "ready: OK to read", "READY NO3", "ready: OK", "READY NO3", True)),
    ("Measuring", ("NO3", "...", "Measuring", "I 10:48", "Measuring", "I 10:48", False)),
    ("Result", ("NO3 ok", "7.4", "ppm sent", "I 10:44", "NO3 ppm", "ok sent", False)),
    ("Two tests have this colour", ("WHICH TEST?", "NO2", "Nitrite Test Kit", "OK = confirm", "which test?", "Nitrite Test Kit", False)),
    ("Home Assistant answered: trend, dose proposed", ("I ok sent", "50.0", "ppb -10 (60)", "OK: dose 2.1>2.5", "I ppb", "OK:2.1>2.5", False)),
    ("Apply this dose? OK = yes", ("ReefDose 4 #1", "2.5", "2.1 > 2.5 mL/d", "OK = apply", "2.1>2.5 mL/d", "OK = apply", False)),
]


def fit(font, text, width):
    while text and font.getlength(text) > width:
        text = text[:-1]
    return text


def centred(d, x, y, font, text, fill=255):
    d.text((x - font.getlength(text) / 2, y), text, font=font, fill=fill)


def screen(w, h, header, big, line, footer, side1, side2, alert):
    im = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    big = fit(BIG, big, w)
    if h >= 48:
        d.text((0, 0), fit(SMALL, header, w), font=SMALL, fill=255)
        centred(d, w / 2, 12, BIG, big)
        centred(d, w / 2, 40, SMALL, fit(SMALL, line, w))
        footer = fit(SMALL, footer, w - 2)
        if footer:
            if alert:
                d.rectangle([0, h - 12, w, h], fill=255)
            centred(d, w / 2, h - 11, SMALL, footer, 0 if alert else 255)
    else:
        d.text((0, 2), big, font=BIG, fill=255)
        x = min(int(BIG.getlength(big)) + 6, w // 2 + 8)
        d.text((x, 2), fit(SMALL, side1, w - x), font=SMALL, fill=255)
        d.text((x, 18), fit(SMALL, side2, w - x), font=SMALL, fill=255)
    return im


def sheet(w, h, name):
    scale, pad, label_h = 3, 14, 20
    cols = 3
    rows = (len(SCREENS) + cols - 1) // cols
    cell_w, cell_h = w * scale + pad, h * scale + pad + label_h
    out = Image.new("RGB", (cols * cell_w + pad, rows * cell_h + pad), (245, 245, 245))
    d = ImageDraw.Draw(out)
    label = ImageFont.truetype(FONT, 13)
    for i, (title, args) in enumerate(SCREENS):
        x, y = pad + (i % cols) * cell_w, pad + (i // cols) * cell_h
        d.text((x, y), title, font=label, fill=(40, 40, 40))
        im = screen(w, h, *args).resize((w * scale, h * scale), Image.NEAREST)
        lit = Image.new("RGB", im.size, (120, 220, 255))
        out.paste(Image.composite(lit, Image.new("RGB", im.size, (8, 10, 14)), im), (x, y + label_h))
    path = ROOT / "docs" / "img" / name
    out.save(path)
    print("wrote", path)


sheet(128, 64, "screen-096.png")
sheet(128, 32, "screen-091.png")
