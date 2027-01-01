#!/usr/bin/env python3
"""Pictures of what the small screen shows, for the documentation.

Same texts, font and positions as ReefColorimeter::draw(); ESPHome draws the
glyphs a little differently, the layout is the same.

    python3 tools/render_screens.py        -> doc/img/screen-096.png, screen-091.png, screen-menu.png
"""
import re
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


def battery(d, x, pct=78):
    """Level of the cell, as ReefColorimeter::draw_battery_(); returns the width taken."""
    x0 = x - 16
    d.rectangle([x0, 1, x0 + 13, 8], outline=255)
    d.rectangle([x0 + 14, 3, x0 + 15, 6], fill=255)
    d.rectangle([x0 + 2, 3, x0 + 1 + 10 * pct // 100, 6], fill=255)
    return 16


def screen(w, h, header, big, line, footer, side1, side2, alert):
    im = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    big = fit(BIG, big, w)
    if h >= 48:
        d.text((0, 0), fit(SMALL, header, w - battery(d, w) - 2), font=SMALL, fill=255)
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


# The version of the firmware, in the title of the menu
VERSION = re.search(r'^VERSION = "([^"]+)"', (Path(__file__).resolve().parent.parent / "esphome" / "components" /
                    "reef_colorimeter" / "__init__.py").read_text(), re.M).group(1)

# Pages of the menu: title, "n/N", lines (text, value, active), cursor; as ReefColorimeter::draw_menu_()
MENUS = [
    ("MENU entry, OK opens", None),
    ("Menu", ("MENU v" + VERSION, "1/6", [("Measure", "", 1), ("Timers", "1", 1), ("Results", "2", 1), ("Settings", "", 1),
                              ("Power off", "", 1), ("< Close", "", 1)], 0)),
    ("Measure", ("MEASURE", "3/5", [("Auto", "colour", 1), ("Red Sea NO3", "", 1), ("Red Sea NO2", "", 1),
                                    ("Colombo I", "", 1), ("< Back", "", 1)], 2)),
    ("Settings", ("SETTINGS", "4/7", [("My tests", "3/3", 1), ("Calibration", "", 1), ("Sound", "On", 1),
                                      ("Sleep after", "5 min", 1), ("Network", "", 1), ("System", "", 1),
                                      ("< Back", "", 1)], 3)),
    ("My tests", ("MY TESTS", "2/4", [("Red Sea NO3", "[x]", 1), ("Red Sea NO2", "[ ]", 1), ("Colombo I", "[x]", 1),
                                      ("< Back", "", 1)], 1)),
    ("Calibration: age, ! after a year", ("CALIBRATION", "1/4", [("Red Sea NO3", "12d", 1), ("Red Sea NO2", "!14mo", 1),
                                                                  ("Colombo I", "--", 1), ("< Back", "", 1)], 0)),
    ("Network", ("NETWORK", "4/4", [("IP", "192.168.1.50", 0), ("Wi-Fi", "Reef", 0), ("Home Assistant", "yes", 0),
                                    ("< Back", "", 1)], 3)),
    ("Power off? No first", ("POWER OFF?", "1/4", [("No", "", 1), ("Yes", "", 1), ("Timers are lost", "", 0),
                                                   ("Wake: press", "", 0)], 0)),
    ("Going to sleep", None),
]


def menu_screen(w, h, title, footer, lines, cursor):
    im = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    row_h, y0 = 12, 0
    if h >= 48:
        right = w - battery(d, w) - 4
        d.text((0, 0), fit(SMALL, title, right - 28), font=SMALL, fill=255)
        d.text((right - SMALL.getlength(footer), 0), footer, font=SMALL, fill=255)
        d.line([0, row_h - 1, w, row_h - 1], fill=255)
        y0 = row_h + 1
    rows = max(1, (h - y0) // row_h)
    n = len(lines)
    first = max(0, min(cursor - rows + 2, max(0, n - rows)))
    for r in range(rows):
        if first + r >= n:
            break
        text, value, active = lines[first + r]
        y = y0 + r * row_h
        sel = first + r == cursor
        fill = 0 if sel else 255
        if sel:
            d.rectangle([0, y, w, y + row_h - 1], fill=255)
        value = fit(SMALL, value, max(w / 2, w - SMALL.getlength(text) - 10))
        vw = SMALL.getlength(value) if value else 0
        if value:
            d.text((w - 2 - vw, y + 1), value, font=SMALL, fill=fill)
        x = 2 if active else 0
        d.text((x, y + 1), fit(SMALL, text, w - x - vw - 6), font=SMALL, fill=fill)
    return im


def menu_sheet(w, h, name):
    entries = []
    for title, args in MENUS:
        if args is None and title.startswith("MENU"):
            entries.append((title, screen(w, h, "MENU", "MENU", "OK = open", "", "OK = open", "", False)))
        elif args is None:
            entries.append((title, screen(w, h, "SLEEP", "zzz", "press to wake", "", "press to wake", "", False)))
        else:
            entries.append((title, menu_screen(w, h, *args)))
    write_sheet(entries, w, h, name)


def sheet(w, h, name):
    write_sheet([(title, screen(w, h, *args)) for title, args in SCREENS], w, h, name)


def write_sheet(entries, w, h, name):
    scale, pad, label_h = 3, 14, 20
    cols = 3
    rows = (len(entries) + cols - 1) // cols
    cell_w, cell_h = w * scale + pad, h * scale + pad + label_h
    out = Image.new("RGB", (cols * cell_w + pad, rows * cell_h + pad), (245, 245, 245))
    d = ImageDraw.Draw(out)
    label = ImageFont.truetype(FONT, 13)
    for i, (title, im) in enumerate(entries):
        x, y = pad + (i % cols) * cell_w, pad + (i // cols) * cell_h
        d.text((x, y), title, font=label, fill=(40, 40, 40))
        im = im.resize((w * scale, h * scale), Image.NEAREST)
        lit = Image.new("RGB", im.size, (120, 220, 255))
        out.paste(Image.composite(lit, Image.new("RGB", im.size, (8, 10, 14)), im), (x, y + label_h))
    path = ROOT / "doc" / "img" / name
    out.save(path)
    print("wrote", path)


sheet(128, 64, "screen-096.png")
sheet(128, 32, "screen-091.png")
menu_sheet(128, 64, "screen-menu.png")
