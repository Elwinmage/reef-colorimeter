#!/usr/bin/env python3
"""Drawings of the menu for the documentation: its pages, and how the screens
follow each other. The texts are those of the screen; they are looked up in
ui.cpp, so that a renamed line makes this script fail instead of the drawing lie.

    python3 tools/render_menu_map.py       -> doc/img/menu-map.svg, screen-flow.svg
"""
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = (ROOT / "esphome/components/reef_colorimeter/ui.cpp").read_text(encoding="utf-8")

ROW, HEAD, WIDTH = 19, 24, 158
# Kinds of lines: opens a page, does it and leaves the menu, does it and stays, only shown
OPEN, LEAVE, STAY, INFO = "open", "leave", "stay", "info"
COLOURS = {OPEN: "#1d3b53", LEAVE: "#1b7f4b", STAY: "#b45f06", INFO: "#8a949c"}

# page: (column, y, title, [(text, value, kind, page opened)])
# "~" before a text: an example or a note, not a text of the source
BACK = ("< Back", "", OPEN, None)
PAGES = {
    "home": (0, 226, "~HOME", [("~AUTO", "", LEAVE, None), ("~NO3", "", LEAVE, None), ("~...", "", LEAVE, None), ("MENU", "", OPEN, "root")]),
    "root": (1, 226, "MENU v", [
        ("Measure", "", OPEN, "measure"), ("Timers", "", OPEN, "timers"), ("Results", "", OPEN, "results"),
        ("Settings", "", OPEN, "settings"), ("Power off", "*", OPEN, "off"), ("< Close", "", OPEN, None)]),
    "measure": (2, 20, "MEASURE", [("Auto", "colour", LEAVE, None), ("~NO3, NO2...", "", LEAVE, None), BACK]),
    "timers": (2, 128, "TIMERS", [("~NO3", "4:32", STAY, None), ("Start...", "", OPEN, "start"), BACK]),
    "results": (2, 236, "RESULTS", [("Send waiting", "3", STAY, None), ("Dose to confirm", "1", LEAVE, None), ("Last values", "", OPEN, "last"), BACK]),
    "settings": (2, 363, "SETTINGS", [
        ("My tests", "3/3", OPEN, "tests"), ("Calibration", "", OPEN, "calib"), ("Sound", "On", STAY, None),
        ("Sleep after", "5 min *", OPEN, "sleep"), ("Network", "", OPEN, "network"), ("System", "", OPEN, "system"), BACK]),
    "off": (2, 547, "POWER OFF?", [("No", "", OPEN, None), ("Yes", "", LEAVE, None), ("Wake: press", "", INFO, None)]),
    "start": (3, 20, "START TIMER", [("~NO3", "9:00", LEAVE, None), ("~...", "", LEAVE, None), BACK]),
    "last": (3, 116, "LAST VALUES", [("~NO3", "7.4 2d", INFO, None), ("~...", "", INFO, None), BACK]),
    "tests": (3, 212, "MY TESTS", [("~NO3", "[x]", STAY, None), ("~...", "", STAY, None), BACK]),
    "calib": (3, 308, "CALIBRATION", [("~NO3", "2mo", OPEN, "notice"), ("~...", "", OPEN, None), BACK]),
    "sleep": (3, 404, "SLEEP AFTER", [("~Never", "", STAY, None), ("~1 min ... 1 h", "", STAY, None), BACK]),
    "network": (3, 500, "NETWORK", [("IP", "", INFO, None), ("Wi-Fi", "", INFO, None), ("Home Assistant", "", INFO, None), BACK]),
    "system": (3, 615, "SYSTEM", [("Version", "", INFO, None), ("Restart", "", OPEN, "restart"), BACK]),
    "notice": (4, 308, "CALIBRATE", [("~on 192.168...", "", INFO, None)]),
    "restart": (4, 625, "RESTART?", [("No", "", OPEN, None), ("Yes", "", LEAVE, None)]),
}


def text_of(text):
    if text.startswith("~"):
        return text[1:]
    assert f'"{text}"' in SOURCE or f'"{text}' in SOURCE, f"not in ui.cpp: {text}"
    return text


def svg(width, height, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" width="{width}" height="{height}" '
            f'font-family="Verdana, DejaVu Sans, Arial, sans-serif" font-size="11.5">\n'
            f'<defs><marker id="a" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
            f'<path d="M0 0L8 4L0 8z" fill="#5b7083"/></marker></defs>\n'
            f'<rect width="{width}" height="{height}" fill="#ffffff"/>\n' + "\n".join(body) + "\n</svg>\n")


def menu_map():
    left = lambda col: 16 + col * (WIDTH + 46)
    out, links = [], []
    for name, (col, y, title, lines) in PAGES.items():
        x, h = left(col), HEAD + ROW * len(lines) + 5
        out.append(f'<rect x="{x}" y="{y}" width="{WIDTH}" height="{h}" rx="6" fill="#f4f8fb" stroke="#1d3b53"/>')
        out.append(f'<path d="M{x} {y + HEAD - 3}v-{HEAD - 9}a6 6 0 0 1 6-6h{WIDTH - 12}a6 6 0 0 1 6 6v{HEAD - 9}z" fill="#1d3b53"/>')
        shown = text_of(title) + ("x.y.z" if name == "root" else "")
        out.append(f'<text x="{x + 9}" y="{y + 15}" fill="#fff" font-weight="bold">{escape(shown)}</text>')
        for i, (text, value, kind, target) in enumerate(lines):
            ty = y + HEAD + ROW * i + 12
            weight = ' font-weight="bold"' if kind in (LEAVE, STAY) else ""
            colour = "#5b7083" if text in ("< Back", "< Close") else COLOURS[kind]
            out.append(f'<text x="{x + 9}" y="{ty}" fill="{colour}"{weight}>{escape(text_of(text))}</text>')
            if value:
                out.append(f'<text x="{x + WIDTH - 9}" y="{ty}" text-anchor="end" fill="{colour}">{escape(value)}</text>')
            if target:
                tcol, tyy = PAGES[target][0], PAGES[target][1] + 11
                x1, y1, x2 = x + WIDTH, ty - 4, left(tcol)
                links.append(f'<path d="M{x1} {y1}C{x1 + 26} {y1} {x2 - 28} {tyy} {x2 - 2} {tyy}" fill="none" stroke="#5b7083" stroke-width="1.4" marker-end="url(#a)"/>')
    return svg(left(4) + WIDTH + 16, 722, links + out)


# How the screens follow each other: name: (x, y, header, large text, line, colour)
SCREENS = {
    "home": (300, 40, "~TEST 2/4", "~NO3", "~Nitrate", "#1d3b53"),
    "menu": (30, 40, "MENU", "~Measure...", "", "#1d3b53"),
    "timer": (30, 230, "~TEST 2/4", "~NO3", "~8:12 left", "#b45f06"),
    "ready": (30, 420, "~TEST 2/4", "~NO3", "ready: OK to read", "#b45f06"),
    "measuring": (300, 230, "~NO3", "...", "Measuring", "#1f6fb2"),
    "choose": (630, 230, "WHICH TEST?", "~NO2", "OK = confirm", "#7a3fa0"),
    "result": (300, 420, "~NO3 ok", "~7.4", "~ppm sent", "#1b7f4b"),
    "dose": (630, 420, "~Doser #1", "~2.5", "OK = apply", "#7a3fa0"),
    "sleep": (630, 40, "~SLEEP", "~zzz", "~press to wake", "#5b7083"),
}
BOX_W, BOX_H = 150, 92
# path, label, x, y, anchor
FLOW = [
    ("M298 76H183", "press on MENU", 240, 68, "middle"),
    ("M182 100H298", "close / 1 min", 240, 116, "middle"),
    ("M375 134V227", "press", 368, 186, "end"),
    ("M330 134C330 190 180 170 140 228", "long press", 226, 160, "end"),
    ("M105 324V417", "reaction finished", 112, 374, "start"),
    ("M182 466C250 456 220 300 298 286", "press", 238, 462, "start"),
    ("M375 324V417", "", 0, 0, "start"),
    ("M452 262H627", "two tests possible", 550, 254, "middle"),
    ("M680 324C660 390 520 370 447 422", "press", 610, 386, "start"),
    ("M452 456H627", "press, if a dose is due", 540, 448, "middle"),
    ("M452 76H627", "Power off, or idle", 540, 68, "middle"),
    ("M628 100H454", "press", 540, 116, "middle"),
    ("M424 418C478 380 478 180 425 136", "any button", 472, 200, "start"),
    ("M782 466H806V16H375V37", "press: applied, other: left as it is", 705, 532, "middle"),
]


def screen_flow():
    out = []
    for path, label, x, y, anchor in FLOW:
        out.append(f'<path d="{path}" fill="none" stroke="#5b7083" stroke-width="1.6" marker-end="url(#a)"/>')
        if label:
            out.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" fill="#33475a">{escape(label)}</text>')
    for x, y, header, big, line, colour in SCREENS.values():
        out.append(f'<rect x="{x}" y="{y}" width="{BOX_W}" height="{BOX_H}" rx="8" fill="#101820" stroke="{colour}" stroke-width="3"/>')
        cx = x + BOX_W / 2
        out.append(f'<text x="{x + 10}" y="{y + 19}" fill="#cfe6f5">{escape(text_of(header))}</text>')
        size = 24 if len(big) < 9 else 17
        out.append(f'<text x="{cx}" y="{y + 52}" text-anchor="middle" fill="#fff" font-size="{size}" font-weight="bold">{escape(text_of(big))}</text>')
        if line:
            out.append(f'<text x="{cx}" y="{y + 78}" text-anchor="middle" fill="#cfe6f5">{escape(text_of(line))}</text>')
    return svg(826, 548, out)


if __name__ == "__main__":
    for name, drawing in (("menu-map", menu_map()), ("screen-flow", screen_flow())):
        path = ROOT / "doc" / "img" / f"{name}.svg"
        path.write_text(drawing, encoding="utf-8")
        print(path.relative_to(ROOT))
