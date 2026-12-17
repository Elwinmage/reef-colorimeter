#!/usr/bin/env python3
"""The assembly video of the reef colorimeter, drawn from the FreeCAD model.

    freecadcmd tools/video/export_meshes.py     the parts of the model, as triangles
    python3 tools/video/make_video.py           -> reef-colorimeter-assembly-fr.mp4
                                                   and doc/img/video-fr.webp

Exploded view, assembly step by step, a full turn, the calibration plates
(Red Sea then Colombo, with made-up colour cards), then three vials read one
after the other. Then Home Assistant: the results go over Wi-Fi to reeftank
with their trend, and two dosing pumps in assisted dosing propose a dose (a
ReefDose head, answered with the buttons of the device; a Reefdoser EVO
channel, answered from the card). One encoded file per scene, joined at the
end. The documentation shows an animated WebP made from it (smaller, and it
plays by itself on GitHub, as in reef-co2-scrubber); the MP4 stays outside the
repository.

    python3 tools/video/make_video.py --stills 2 30.5 58   only these moments, as PNG, to look at
    python3 tools/video/make_video.py --lang en            English captions
    python3 tools/video/make_video.py --lang fr en         both, drawn once: one file per language

Needs gcc, ffmpeg, numpy and pillow. Working files go to VIDEO_WORK (default:
the system temporary folder + /reef-colorimeter-video).
"""

import argparse
import json
import math
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent.parent
WORK = Path(os.environ.get("VIDEO_WORK") or Path(tempfile.gettempdir()) / "reef-colorimeter-video")
FONT = ROOT / "esphome" / "fonts" / "DejaVuSans-Bold.ttf"
W, H, FPS = 1280, 720, 30
WEBP_W, WEBP_FPS = 768, 12   # the animated WebP of the documentation

# ------------------------------------------------------------------ meshes


def box(x0, y0, z0, x1, y1, z1):
    c = np.array([[x0, y0, z0], [x1, y0, z0], [x1, y1, z0], [x0, y1, z0], [x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]])
    f = [(0, 2, 1), (0, 3, 2), (4, 5, 6), (4, 6, 7), (0, 1, 5), (0, 5, 4), (1, 2, 6), (1, 6, 5), (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7)]
    return c[np.array(f)]


def cylinder(cx, cy, z0, z1, r0, r1=None, n=48, r_in=0.0):
    """A cylinder or a cone, solid or as a tube (r_in: inner radius, same at both ends)."""
    r1 = r0 if r1 is None else r1
    tris = []
    a = np.linspace(0, 2 * math.pi, n + 1)
    for i in range(n):
        c0, s0, c1, s1 = math.cos(a[i]), math.sin(a[i]), math.cos(a[i + 1]), math.sin(a[i + 1])
        p = lambda r, c, s, z: (cx + r * c, cy + r * s, z)
        tris += [(p(r0, c0, s0, z0), p(r0, c1, s1, z0), p(r1, c1, s1, z1)), (p(r0, c0, s0, z0), p(r1, c1, s1, z1), p(r1, c0, s0, z1))]
        if r_in > 0:
            tris += [(p(r_in, c0, s0, z0), p(r_in, c1, s1, z1), p(r_in, c1, s1, z0)), (p(r_in, c0, s0, z0), p(r_in, c0, s0, z1), p(r_in, c1, s1, z1))]
            for z, r in ((z0, r0), (z1, r1)):
                tris += [(p(r_in, c0, s0, z), p(r, c0, s0, z), p(r, c1, s1, z)), (p(r_in, c0, s0, z), p(r, c1, s1, z), p(r_in, c1, s1, z))]
        else:
            tris += [((cx, cy, z0), p(r0, c1, s1, z0), p(r0, c0, s0, z0)), ((cx, cy, z1), p(r1, c0, s0, z1), p(r1, c1, s1, z1))]
    return np.array(tris, dtype=float)


def load_model():
    model = json.loads((WORK / "model.json").read_text())
    meshes = {}
    data = (WORK / "meshes.bin").read_bytes()
    i = 0
    while i < len(data):
        (n,) = struct.unpack_from("<I", data, i)
        name = data[i + 4:i + 4 + n].decode()
        (count,) = struct.unpack_from("<I", data, i + 4 + n)
        i += 8 + n
        meshes[name] = np.frombuffer(data, dtype="<f4", count=count * 9, offset=i).reshape(count, 3, 3).astype(float)
        i += count * 36
    return model["params"], meshes


SOLID, GLASS, LIGHT = 0.0, 1.0, 2.0


class Scene:
    """Objects (triangles, colour, kind) and the group each one moves with."""

    def __init__(self):
        self.names, self.tris, self.colours, self.kinds, self.groups = [], [], [], [], []

    def add(self, name, tris, colour, group, kind=SOLID):
        self.names.append(name)
        self.tris.append(np.asarray(tris, dtype=np.float32))
        self.colours.append([c / 255 for c in colour])
        self.kinds.append(kind)
        self.groups.append(group)

    def write(self, path):
        with open(path, "wb") as f:
            f.write(struct.pack("<I", len(self.names)))
            for tris, colour, kind in zip(self.tris, self.colours, self.kinds):
                f.write(struct.pack("<I3ff", len(tris), *colour, kind))
                f.write(tris.astype("<f4").tobytes())


DARK, BLACK, WHITE = (88, 92, 101), (40, 41, 46), (238, 238, 233)
# Made-up charts: pinks for nitrate and nitrite, yellows for iodine
PINK = [(250, 232, 240), (242, 200, 222), (228, 160, 200), (206, 116, 172), (178, 74, 140), (150, 40, 110)]
PALE = [(252, 240, 244), (250, 222, 232), (246, 196, 214), (240, 166, 194), (232, 132, 172), (220, 96, 150)]
GOLD = [(250, 240, 200), (246, 226, 150), (242, 206, 104), (236, 180, 70), (226, 146, 44), (215, 110, 30)]
VIALS = {"i": (238, 206, 72), "no3": (214, 178, 216), "no2": (244, 196, 210)}


def build_scene(p, meshes):
    s = Scene()
    cx, cy, lid, top = p["cx"], p["cy"], p["lens_z"], p["deck_z1"]
    s.add("Hood", meshes["Hood"], DARK, "hood")
    s.add("Sled", meshes["Sled"], (104, 108, 118), "sled")
    s.add("PlateVial", meshes["PlateVial"], WHITE, "plate_vial")
    s.add("PlateRedSea", meshes["PlateRedSea"], WHITE, "plate_rs")
    s.add("PlateColombo", meshes["PlateColombo"], WHITE, "plate_co")
    s.add("Diffuser", meshes["Diffuser"], (250, 250, 250), "diffuser")
    s.add("Hat", meshes["Hat"], DARK, "hat")
    s.add("BoardHolder", meshes["BoardHolder"], BLACK, "board")
    s.add("BatteryTray", meshes["BatteryTray"], BLACK, "battery")
    s.add("TopDeck", meshes["TopDeck"], (96, 106, 122), "deck")
    s.add("TopPanel", meshes["TopPanel"], (44, 116, 176), "panel")

    # Camera board in its holder, battery in its tray
    bx, by = p["bd_x0"] + 0.4, p["bd_y0"] + 0.4
    s.add("board_pcb", box(bx, by, lid, bx + 27, by + 40, lid + 1.6), (24, 96, 62), "board")
    s.add("board_module", np.concatenate([box(bx + 4.5, by + 12, lid + 1.6, bx + 22.5, by + 34, lid + 4.6),
                                          box(bx + 9, by + 36.5, lid + 1.6, bx + 18, by + 43.5, lid + 4.8)]), (176, 178, 182), "board")
    tx, ty = p["tray_x0"] + 0.6, p["tray_y0"] + 0.6
    s.add("battery_cell", box(tx, ty, lid, tx + p["tray_x"] - 1.2, ty + p["tray_y"] - 1.2, lid + 10), (58, 110, 196), "battery")
    s.add("buzzer", cylinder(p["snd_x"], p["snd_y"], p["deck_top_z"] - 8.5, p["deck_top_z"], 6.0), BLACK, "deck")

    # On the panel: screen, three keyboard switches, LED, four screws
    sx = p["open_x0"] + 3 + p["scr_rim_t"] + (p["oled096_pcb_w"] + 2 * p["scr_clr"]) / 2
    sy = p["ctl_cy"] + p["oled096_win_d"]
    s.add("screen_board", box(sx - 13.7, p["ctl_cy"] - 14, top - 2.6, sx + 13.7, p["ctl_cy"] + 14, top - 1.0), (22, 44, 96), "panel")
    s.add("screen_glass", box(sx - 11.3, sy - 6.0, top - 1.0, sx + 11.3, sy + 6.0, top + 0.5), (14, 15, 18), "panel")
    s.add("screen_on", box(sx - 10.6, sy - 5.2, top + 0.5, sx + 10.6, sy + 5.2, top + 0.7), (120, 220, 255), "screen_on", LIGHT)
    bodies, caps = [], []
    for i in range(3):
        kx, ky = p["btn_x0"] - i * p["btn_pitch"], p["ctl_cy"]
        bodies.append(box(kx - 7, ky - 7, top - 5, kx + 7, ky + 7, top + p["ctl_t"] + 5.5))
        caps.append(box(kx - 8.6, ky - 8.6, top + p["ctl_t"] + 5.5, kx + 8.6, ky + 8.6, top + p["ctl_t"] + 12.5))
    s.add("key_bodies", np.concatenate(bodies), BLACK, "panel")
    s.add("key_caps", np.concatenate(caps), (232, 232, 226), "panel")
    led = cylinder(p["led_x"], p["ctl_cy"] + p["led_pitch"], top - 2, top + p["ctl_t"] + 2.6, 2.5)
    s.add("led_off", led, (214, 214, 214), "led_off")
    for name, colour in (("blue", (70, 130, 255)), ("green", (60, 220, 110)), ("yellow", (255, 208, 50)), ("violet", (176, 96, 255))):
        s.add("led_" + name, led, colour, "led_" + name, LIGHT)
    lap = p["ctl_lap"] / 2
    screws = [cylinder(x, y, top + p["ctl_t"], top + p["ctl_t"] + 1.8, 2.8, n=24)
              for x in (p["ctl_x0"] + lap, p["ctl_x0"] + p["ctl_w"] - lap) for y in (p["ctl_y0"] + lap, p["ctl_y0"] + p["ctl_d"] - lap)]
    s.add("screws", np.concatenate(screws), (188, 190, 196), "screws")

    # Made-up colour cards on the calibration plates
    z = p["floor_t"] + p["plate_t"]
    w, h = p["rs_w"], p["rs_h"]
    s.add("card_rs", box(cx - w / 2, cy - h / 2, z, cx + w / 2, cy + h / 2, z + 0.6), (252, 252, 250), "plate_rs")
    for row, colours in enumerate((PINK, PALE)):
        for i, colour in enumerate(colours):
            x0, y0 = cx - w / 2 + 9 + i * 16, cy + (6 if row == 0 else -24)
            s.add(f"rs_{row}_{i}", box(x0, y0, z + 0.6, x0 + 12, y0 + 16, z + 0.9), colour, "plate_rs")
    s.add("rs_title", box(cx - w / 2 + 9, cy + h / 2 - 9, z + 0.6, cx + 12, cy + h / 2 - 5, z + 0.9), (60, 60, 66), "plate_rs")
    w, h = p["co_w"], p["co_h"]
    s.add("card_co", box(cx - w / 2, cy - h / 2, z, cx + w / 2, cy + h / 2, z + 0.6), (252, 252, 250), "plate_co")
    for i, colour in enumerate(GOLD):
        y0 = cy - h / 2 + 7 + i * 12.2
        for x0 in (cx - w / 2 + 8, cx + w / 2 - 36):
            s.add(f"co_{i}_{x0 < cx}", box(x0, y0, z + 0.6, x0 + 28, y0 + 9.4, z + 0.9), colour, "plate_co")
    s.add("co_ring", cylinder(cx, cy, z + 0.6, z + 0.9, 14.5, r_in=13.2), (60, 60, 66), "plate_co")

    # Vials: glass, and the coloured liquid inside
    base = z - p["vial_depth"]
    r0, r1, vh = p["vial_d"] / 2, p["vial_top_d"] / 2, p["vial_h"]
    glass = np.concatenate([cylinder(cx, cy, base, base + vh, r0, r1, r_in=r0 - 1.3), cylinder(cx, cy, base, base + 1.4, r0 - 1.3)])
    for key, colour in VIALS.items():
        s.add("glass_" + key, glass, (226, 238, 244), "vial_" + key, GLASS)
        s.add("liquid_" + key, cylinder(cx, cy, base + 1.4, base + 31, r0 - 1.5, r0 - 1.3), colour, "vial_" + key)
    return s


# ------------------------------------------------------------------ timeline


def smooth(x):
    x = min(1.0, max(0.0, x))
    return x * x * (3 - 2 * x)


def ramp(t, t0, t1, a, b):
    """a before t0, b after t1, eased in between."""
    return a + (b - a) * smooth((t - t0) / (t1 - t0))


TITLE = 3.5
STEP = 2.7
ASSEMBLED = TITLE + 8 * STEP          # 25.1
TURN_END = ASSEMBLED + 7.0            # 32.1
RS_END = TURN_END + 10.0              # 42.1
CO_END = RS_END + 9.0                 # 51.1
I_END = CO_END + 10.0                 # 61.1
NO3_END = I_END + 8.0                 # 69.1
NO2_END = NO3_END + 8.0               # 77.1
CLOSE_END = NO2_END + 3.2             # 80.3   last vial out, sled closed
WIFI_END = CLOSE_END + 10.5           # 90.8   results to Home Assistant
RSD_END = WIFI_END + 12.5             # 103.3  ReefDose: answered on the device
AMD_END = RSD_END + 11.5              # 114.8  Reefdoser EVO: answered on the card
END = AMD_END + 5.5                   # 120.3
SCENES = [("title", 0, TITLE), ("assembly", TITLE, ASSEMBLED), ("turn", ASSEMBLED, TURN_END), ("redsea", TURN_END, RS_END),
          ("colombo", RS_END, CO_END), ("iodine", CO_END, I_END), ("nitrate", I_END, NO3_END), ("nitrite", NO3_END, NO2_END),
          ("close", NO2_END, CLOSE_END), ("wifi", CLOSE_END, WIFI_END), ("dose_redsea", WIFI_END, RSD_END),
          ("dose_aquamedic", RSD_END, AMD_END), ("end", AMD_END, END)]
# Home Assistant part, in seconds from the start of its scene: when the device
# asks (LED violet, blinking) and when the pump has taken the dose (LED green)
RSD_ASK, RSD_DONE = 1.8, 8.6
AMD_ASK, AMD_DONE = 1.6, 7.2
HA_SHIFT = 170.0  # how far right of the device the camera looks in the Home Assistant part (mm)
OUT = -128.0      # sled pulled out
ABOVE = 150.0     # where plates and vials come from
# Exploded view: the gap under each level of the stack. A level comes down
# at its step of the assembly, and everything above follows: the stack closes
# from the bottom, and the camera comes closer as it gets shorter.
GAPS = [("diffuser", 40, 1), ("hat", 38, 2), ("electronics", 34, 4), ("deck", 48, 5), ("panel", 48, 6), ("screws", 28, 6.5)]
STACK_OPEN = sum(gap for _, gap, _ in GAPS)   # 236


def measure_times(t0, sled_in):
    """Start and end of a reading, relative to a scene that starts at t0."""
    return t0 + sled_in + 1.4, t0 + sled_in + 3.8


def state(t):
    """Offset (x, y, z) and opacity of every group at time t, and the camera."""
    g = {}

    def put(name, x=0.0, y=0.0, z=0.0, alpha=1.0):
        g[name] = (x, y, z, alpha)

    # --- assembly: the gaps of the exploded view close one after the other
    put("hood")
    height, levels = 0.0, {}
    for name, gap, step in GAPS:
        t0 = TITLE + step * STEP
        height += gap * (1.0 - smooth((t - t0 - 0.2) / 1.4))
        levels[name] = height
    for name in ("diffuser", "hat", "deck", "panel", "screws"):
        put(name, z=levels[name])
    # the camera board lands one step before the battery, on the same level
    put("board", z=levels["hat"] + 34 * (1.0 - smooth((t - TITLE - 3 * STEP - 0.2) / 1.4)))
    put("battery", z=levels["electronics"])
    stack = levels["screws"]
    for name in ("led_off", "led_blue", "led_green", "led_yellow", "led_violet", "screen_on"):
        put(name, z=g["panel"][2], alpha=0.0)

    # --- the sled, and what is on it
    t0 = TITLE + 7 * STEP
    sled = ramp(t, t0 + 1.2, t0 + 2.5, -165, 0)
    plate_vial = (ramp(t, t0 + 0.1, t0 + 1.1, 45, 0), 1.0)
    plate_rs = plate_co = (ABOVE, 0.0)
    vials = {k: (ABOVE, 0.0) for k in VIALS}
    ghost = 1.0
    led = "off"

    def swap(start, old, new):
        """`old` goes up and fades between start and start+1.1, `new` comes down from start+1.1 to start+2.4."""
        up = (ramp(t, start, start + 1.1, 0, ABOVE), 1.0 - smooth((t - start - 0.6) / 0.5)) if old else None
        down = (ramp(t, start + 1.1, start + 2.4, ABOVE, 0), smooth((t - start - 1.1) / 0.35))
        return up, down

    def reading(start, end):
        nonlocal ghost, led
        if start - 0.4 <= t <= end + 0.4:
            ghost = 1.0 - 0.78 * min(smooth((t - start + 0.4) / 0.4), 1.0 - smooth((t - end) / 0.4))
        if start <= t < (start + end) / 2:
            led = "blue"
        elif (start + end) / 2 <= t <= end + 0.6:
            led = "green"

    if t >= TURN_END:  # Red Sea plate
        a = TURN_END
        sled = ramp(t, a + 0.2, a + 1.5, 0, OUT)
        up, down = swap(a + 1.6, True, True)
        plate_vial, plate_rs = up, down
        sled = ramp(t, a + 4.6, a + 5.9, sled, 0)
        reading(a + 6.2, a + 7.9)
        sled = ramp(t, a + 8.4, a + 9.7, sled, OUT)
    if t >= RS_END:  # Colombo plate
        a = RS_END
        up, down = swap(a + 0.1, True, True)
        plate_rs, plate_co = up, down
        sled = ramp(t, a + 3.0, a + 4.3, OUT, 0)
        reading(a + 4.6, a + 6.3)
        sled = ramp(t, a + 6.9, a + 8.2, sled, OUT)
    if t >= CO_END:  # vial plate back, then the iodine vial
        a = CO_END
        up, down = swap(a + 0.1, True, True)
        plate_co, plate_vial = up, down
        plate_rs = (ABOVE, 0.0)
        vials["i"] = (ramp(t, a + 2.7, a + 3.9, ABOVE, 0), smooth((t - a - 2.7) / 0.35))
        sled = ramp(t, a + 4.3, a + 5.6, OUT, 0)
        reading(*measure_times(a, 4.3))
        sled = ramp(t, a + 8.5, a + 9.8, sled, OUT)
    if t >= I_END:  # nitrate
        a = I_END
        plate_co = (ABOVE, 0.0)
        plate_vial = (0, 1.0)
        up, down = swap(a + 0.0, True, True)
        vials["i"], vials["no3"] = up, down
        sled = ramp(t, a + 2.6, a + 3.9, OUT, 0)
        reading(*measure_times(a, 2.6))
        sled = ramp(t, a + 6.7, a + 7.9, sled, OUT)
    if t >= NO3_END:  # nitrite
        a = NO3_END
        up, down = swap(a + 0.0, True, True)
        vials["i"] = (ABOVE, 0.0)
        vials["no3"], vials["no2"] = up, down
        sled = ramp(t, a + 2.6, a + 3.9, OUT, 0)
        reading(*measure_times(a, 2.6))
        sled = ramp(t, a + 6.7, a + 7.9, sled, OUT)
    if t >= NO2_END:  # the last vial is taken out, the sled closed
        a = NO2_END
        vials["no3"] = (ABOVE, 0.0)
        vials["no2"] = (ramp(t, a + 0.1, a + 1.2, 0, ABOVE), 1.0 - smooth((t - a - 0.7) / 0.5))
        sled = ramp(t, a + 1.5, a + 2.8, OUT, 0)

    # Home Assistant: a dose proposed is a question (violet, blinking) until it is answered
    for a, ask, done in ((WIFI_END, RSD_ASK, RSD_DONE), (RSD_END, AMD_ASK, AMD_DONE)):
        if a + ask <= t < a + done - 2.2:
            led = "violet" if int((t - a - ask) * 3) % 2 == 0 else "off"
        elif a + done <= t < a + done + 3.0:
            led = "green"

    put("sled", y=sled, alpha=ghost)
    g["hood"] = (0, 0, 0, ghost)
    put("plate_vial", y=sled, z=plate_vial[0], alpha=plate_vial[1])
    put("plate_rs", y=sled, z=plate_rs[0], alpha=plate_rs[1])
    put("plate_co", y=sled, z=plate_co[0], alpha=plate_co[1])
    for key, (z, alpha) in vials.items():
        put("vial_" + key, y=sled, z=z, alpha=alpha)
    # powered once assembled: the screen is lit, the LED tells the state
    if t >= ASSEMBLED - 0.5:
        g["screen_on"] = (0, 0, 0, 1.0)
    g["led_" + led] = (0, 0, g["panel"][2], 1.0)

    # --- camera: azimuth and elevation in degrees, distance, target
    turn = 360.0 * smooth((t - ASSEMBLED - 0.2) / (TURN_END - ASSEMBLED - 0.4))
    az = ramp(t, 0, ASSEMBLED, -64, -50) + turn
    el = ramp(t, 0, ASSEMBLED, 14, 21)
    # framed on the stack: far while it is open, closer as it closes
    k = stack / STACK_OPEN
    dist = 730 + 450 * k
    target = np.array([76.0, 55 - 55 * k, 100 + 100 * k])
    # from the side and from higher for the plates and the vials (the door of
    # the sled would hide them from the front), back at the end
    k = smooth((t - TURN_END) / 1.3) - smooth((t - NO2_END - 1.2) / 1.6)
    az += k * 24
    el += k * 15
    dist += k * 60
    target += k * np.array([-10.0, -70.0, 2.0])
    # Home Assistant part: the device moves to the left third, the right of the
    # picture is for the card and the pump
    k = smooth((t - CLOSE_END + 0.6) / 1.6) - smooth((t - AMD_END - 0.3) / 1.6)
    az += k * -10
    el += k * 12
    dist += k * 60
    a = math.radians(az)
    target += k * (HA_SHIFT * np.array([-math.sin(a), math.cos(a), 0.0]) + np.array([0.0, 0.0, 45.0]))
    e, a = math.radians(el), math.radians(az)
    eye = target + dist * np.array([math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)])
    return g, eye, target


def write_frames(scene, times, path):
    with open(path, "wb") as f:
        f.write(struct.pack("<I", len(times)))
        for t in times:
            groups, eye, target = state(t)
            f.write(struct.pack("<8f", *eye, *target, 30.0, 0.0))
            for group in scene.groups:
                f.write(struct.pack("<4f", *groups[group]))


# ------------------------------------------------------------------ captions and the small screen

TEXT = {
    "fr": {
        "title": "Colorimètre récifal · montage et utilisation",
        "steps": ["1 · Le capot : quatre parois, pas de fond", "2 · Le diffuseur, en haut du capot", "3 · Le chapeau : éclairage et couvercle",
                  "4 · La carte caméra dans son support", "5 · La batterie dans son bac", "6 · Le pont, posé sur le couvercle",
                  "7 · Le panneau : écran, boutons, LED, quatre vis", "8 · La plaque à fiole dans le tiroir, le tiroir dans le capot"],
        "turn": "Le boîtier assemblé",
        "rs": ["Étalonnage : on tire le tiroir", "La plaque Red Sea, avec la carte du kit", "Tiroir fermé : la carte est photographiée, une fois pour toutes"],
        "co": ["La plaque Colombo et sa carte", "Même photo, pour ce kit"],
        "i": ["Mesure : la plaque à fiole revient", "La fiole d'iode dans son logement", "Lecture : la couleur est comparée à la carte"],
        "no3": ["Fiole suivante : nitrate", "Lecture"],
        "no2": ["Puis le nitrite", "Lecture"],
        "close": "Trois tests lus",
        "wifi": ["En Wi-Fi, chaque résultat part vers Home Assistant", "Enregistré dans reeftank, avec sa tendance"],
        "rsd": ["Dosage assisté : la ReefDose propose 2,1 → 2,5 mL/j", "OK, puis OK encore sur le boîtier",
                "La pompe a pris la nouvelle dose"],
        "amd": ["Même chose avec un Reefdoser EVO d'Aqua Medic", "Ou la réponse depuis la carte : Appliquer",
                "Sans votre accord, aucune pompe n'est réglée"],
        "end": "Plans, firmware et guide : github.com/Elwinmage/reef-colorimeter",
        "measuring": "Mesure",
    },
    "en": {
        "title": "Reef colorimeter · assembly and use",
        "steps": ["1 · The hood: four walls, no floor", "2 · The diffuser, at the top of the hood", "3 · The hat: light and lid",
                  "4 · The camera board in its holder", "5 · The battery in its tray", "6 · The deck, standing on the lid",
                  "7 · The panel: screen, buttons, LED, four screws", "8 · The vial plate in the sled, the sled in the hood"],
        "turn": "The device, assembled",
        "rs": ["Calibration: pull the sled out", "The Red Sea plate, with the card of the kit", "Sled closed: the card is photographed, once"],
        "co": ["The Colombo plate and its card", "Same photo, for this kit"],
        "i": ["Measurement: the vial plate is back", "The iodine vial in its seat", "Reading: the colour is compared with the card"],
        "no3": ["Next vial: nitrate", "Reading"],
        "no2": ["Then nitrite", "Reading"],
        "close": "Three tests read",
        "wifi": ["Over Wi-Fi, every result goes to Home Assistant", "Recorded in reeftank, with its trend"],
        "rsd": ["Assisted dosing: the ReefDose proposes 2.1 → 2.5 mL/d", "OK, then OK again on the device",
                "The pump has taken the new dose"],
        "amd": ["The same with an Aqua Medic Reefdoser EVO", "Or the answer from the card: Apply",
                "Without your yes, no pump is changed"],
        "end": "CAD, firmware and guide: github.com/Elwinmage/reef-colorimeter",
        "measuring": "Measuring",
    },
}
# What the small screen shows after each reading: header, value, line
RESULTS = {"i": ("I ok", "0.06", "ppm"), "no3": ("NO3 ok", "5.0", "ppm"), "no2": ("NO2 ok", "0.05", "ppm")}


def captions(lang):
    """(start, end, text) in video time."""
    tx = TEXT[lang]
    out = [(0.3, TITLE - 0.2, tx["title"])]
    out += [(TITLE + i * STEP + 0.1, TITLE + (i + 1) * STEP - 0.1, text) for i, text in enumerate(tx["steps"])]
    out.append((ASSEMBLED + 0.3, TURN_END - 0.3, tx["turn"]))
    a = TURN_END
    out += [(a + 0.2, a + 1.6, tx["rs"][0]), (a + 1.8, a + 5.8, tx["rs"][1]), (a + 6.0, a + 9.8, tx["rs"][2])]
    a = RS_END
    out += [(a + 0.2, a + 4.3, tx["co"][0]), (a + 4.5, a + 8.8, tx["co"][1])]
    a = CO_END
    out += [(a + 0.2, a + 2.6, tx["i"][0]), (a + 2.8, a + 5.5, tx["i"][1]), (a + 5.7, a + 9.8, tx["i"][2])]
    for key, a in (("no3", I_END), ("no2", NO3_END)):
        out += [(a + 0.2, a + 3.9, tx[key][0]), (a + 4.0, a + 7.8, tx[key][1])]
    out.append((NO2_END + 1.4, CLOSE_END - 0.1, tx["close"]))
    a = CLOSE_END
    out += [(a + 0.6, a + 5.4, tx["wifi"][0]), (a + 5.6, a + 10.3, tx["wifi"][1])]
    a = WIFI_END
    out += [(a + 0.2, a + 4.0, tx["rsd"][0]), (a + 4.2, a + 8.4, tx["rsd"][1]), (a + 8.6, a + 12.3, tx["rsd"][2])]
    a = RSD_END
    out += [(a + 0.2, a + 3.8, tx["amd"][0]), (a + 4.0, a + 7.6, tx["amd"][1]), (a + 7.8, a + 11.3, tx["amd"][2])]
    out.append((AMD_END + 1.2, END - 0.2, tx["end"]))
    return out


def screens(lang):
    """(start, end, picture) in video time: the small screen while reading and with the result."""
    out = []
    for key, a, sled_in in (("i", CO_END, 4.3), ("no3", I_END, 2.6), ("no2", NO3_END, 2.6)):
        start, end = measure_times(a, sled_in)
        mid = (start + end) / 2
        label = RESULTS[key][0].split()[0]
        out.append((start, mid, screen_picture(label, "...", TEXT[lang]["measuring"], f"screen_{key}_0_{lang}.png")))
        out.append((mid, end + 1.6, screen_picture(*RESULTS[key], f"screen_{key}_1.png")))
    out = [at(a, b, path, 36, 36, fade=False) for a, b, path in out]
    return out + ha_overlays(lang)


def screen_picture(header, big, line, name, footer="", alert=False, scale=3):
    """The 0.96 inch screen, `scale` times its size, as the firmware draws it."""
    small, large = ImageFont.truetype(str(FONT), 10), ImageFont.truetype(str(FONT), 22)
    im = Image.new("L", (128, 64), 0)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.text((0, 0), header, font=small, fill=255)
    d.text((64 - large.getlength(big) / 2, 12), big, font=large, fill=255)
    d.text((64 - small.getlength(line) / 2, 40) if not footer else (64 - small.getlength(line) / 2, 37), line, font=small, fill=255)
    if footer:
        if alert:
            d.rectangle([0, 52, 128, 64], fill=255)
        d.text((64 - small.getlength(footer) / 2, 53), footer, font=small, fill=0 if alert else 255)
    if scale != 3:
        return ha_screen(im, scale, name)
    im = im.resize((384, 192), Image.NEAREST)
    lit = Image.composite(Image.new("RGB", im.size, (120, 220, 255)), Image.new("RGB", im.size, (8, 10, 14)), im)
    frame = Image.new("RGB", (384 + 28, 192 + 28), (30, 32, 38))
    frame.paste(lit, (14, 14))
    path = WORK / name
    frame.save(path)
    return path


# ------------------------------------------------------------------ Home Assistant part

# Where things are in the picture while the device stands on the left third
HA_SCREEN = (24, 20)            # the small screen, drawn larger, with a line to the device
SCREEN_ON_DEVICE = (258, 248)   # where the screen of the device is in the picture
HA_CARD = (608, 22)             # the Home Assistant card
HA_PUMP = (838, 372)            # the dosing pump
WIFI_FROM = (470, 205)          # where the packets leave the device
REGULAR = Path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")


def font(size, bold=True):
    return ImageFont.truetype(str(FONT if bold or not REGULAR.exists() else REGULAR), size)


def ha_screen(im, scale, name):
    """The small screen, `scale` times its size, framed, with a thin line down to the device."""
    w, h = 128 * scale + 20, 64 * scale + 20
    lit = Image.composite(Image.new("RGB", (128 * scale, 64 * scale), (120, 220, 255)),
                          Image.new("RGB", (128 * scale, 64 * scale), (8, 10, 14)), im.resize((128 * scale, 64 * scale), Image.NEAREST))
    tx, ty = SCREEN_ON_DEVICE[0] - HA_SCREEN[0], SCREEN_ON_DEVICE[1] - HA_SCREEN[1]
    pic = Image.new("RGBA", (max(w, tx + 8), max(h, ty + 8)), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    d.line([(w * 0.62, h), (tx, ty)], fill=(30, 32, 38, 200), width=3)
    d.ellipse([tx - 5, ty - 5, tx + 5, ty + 5], fill=(30, 32, 38, 220))
    d.rounded_rectangle([0, 0, w - 1, h - 1], 8, fill=(30, 32, 38, 255))
    pic.paste(lit, (10, 10))
    path = WORK / name
    pic.save(path)
    return path


def rounded_panel(w, h):
    pic = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    d.rounded_rectangle([3, 5, w - 1, h - 1], 16, fill=(0, 0, 0, 40))
    d.rounded_rectangle([0, 0, w - 4, h - 6], 16, fill=(28, 28, 30, 246), outline=(70, 72, 80, 255), width=1)
    return pic, d


HA_TEXT = {
    "fr": {"card": "Home Assistant · reeftank", "tank": "Mon récif · tests d'eau",
           "rows": [("Iode", "0,06 ppm", "▼ 0,01  (0,07)"), ("Nitrate", "5,0 ppm", "▼ 1,0  (6,0)"), ("Nitrite", "0,05 ppm", "=  (0,05)")],
           "assist": "Dosage assisté", "apply": "Appliquer", "later": "Pas maintenant", "done": "✓ Dose réglée sur la pompe",
           "head": "tête", "channel": "canal", "unit": "mL/j", "waiting": "en attente de votre réponse"},
    "en": {"card": "Home Assistant · reeftank", "tank": "My reef · water tests",
           "rows": [("Iodine", "0.06 ppm", "▼ 0.01  (0.07)"), ("Nitrate", "5.0 ppm", "▼ 1.0  (6.0)"), ("Nitrite", "0.05 ppm", "=  (0.05)")],
           "assist": "Assisted dosing", "apply": "Apply", "later": "Not now", "done": "✓ Dose set on the pump",
           "head": "head", "channel": "channel", "unit": "mL/d", "waiting": "waiting for your answer"},
}
DECIMAL = {"fr": lambda v: v.replace(".", ","), "en": lambda v: v}
# The two pumps: (row of the card, device, its head or channel, dose now, dose proposed)
PUMPS = {"rsd": (0, "ReefDose 4", "head", 1, "2.1", "2.5"), "amd": (1, "Reefdoser EVO 5", "channel", 2, "20.0", "22.0")}


def ha_card(lang, rows, pump=None, state="", name="card"):
    """The card: the tests recorded (first `rows` lines), and the dose a pump proposes.

    state: "" (the question), "press" (Apply pressed), "done" (set on the pump)."""
    tx, dec = HA_TEXT[lang], DECIMAL[lang]
    pic, d = rounded_panel(644, 300 if pump else 236)
    d.text((22, 16), tx["card"], font=font(22), fill=(240, 240, 240))
    d.text((22, 46), tx["tank"], font=font(17, False), fill=(160, 164, 172))
    shown = [i for i in range(3) if i < rows] if pump is None else [PUMPS[pump][0]]
    for k, i in enumerate(shown):
        label, value, trend = tx["rows"][i]
        y = 84 + k * 46
        d.rounded_rectangle([18, y - 6, 620, y + 36], 10, fill=(40, 41, 45))
        d.text((32, y + 2), label, font=font(20, False), fill=(225, 225, 225))
        d.text((210, y), value, font=font(23), fill=(255, 255, 255))
        d.text((390, y + 3), trend, font=font(19), fill=(160, 164, 172) if trend.startswith("=") else (255, 166, 64))
    if pump:
        _, device, kind, n, now, new = PUMPS[pump]
        y = 140
        d.text((22, y), tx["assist"] + " · " + device + " · " + tx[kind] + " " + str(n), font=font(18, False), fill=(160, 164, 172))
        d.text((22, y + 30), f"{dec(now)} → {dec(new)} {tx['unit']}", font=font(30), fill=(255, 255, 255))
        if state == "done":
            d.text((22, y + 86), tx["done"], font=font(21), fill=(90, 210, 120))
        else:
            ax, bx = 22, 22 + font(19).getlength(tx["apply"]) + 60
            fill = (120, 190, 255) if state == "press" else (3, 169, 244)
            d.rounded_rectangle([ax, y + 80, bx - 18, y + 122], 10, fill=fill)
            d.text((ax + 21, y + 89), tx["apply"], font=font(19), fill=(255, 255, 255))
            d.rounded_rectangle([bx, y + 80, bx + font(19).getlength(tx["later"]) + 42, y + 122], 10, outline=(110, 112, 120), width=2)
            d.text((bx + 21, y + 89), tx["later"], font=font(19), fill=(200, 200, 205))
            if state == "press":
                # a pointer on the button
                px, py = ax + 70, y + 108
                d.polygon([(px, py), (px, py + 30), (px + 8, py + 23), (px + 14, py + 36), (px + 19, py + 33), (px + 13, py + 21), (px + 23, py + 21)],
                          fill=(255, 255, 255), outline=(20, 20, 20))
            else:
                d.text((bx + font(19).getlength(tx["later"]) + 60, y + 92), tx["waiting"], font=font(15, False), fill=(130, 134, 142))
    path = WORK / f"{name}_{lang}.png"
    pic.save(path)
    return path


def ha_pump(lang, pump, value, done=False):
    """The dosing pump, as a tile: the dose it runs now."""
    tx, dec = HA_TEXT[lang], DECIMAL[lang]
    _, device, kind, n, _, _ = PUMPS[pump]
    pic, d = rounded_panel(414, 150)
    d.rounded_rectangle([20, 22, 92, 120], 12, fill=(64, 66, 74))
    for i in range(4 if pump == "rsd" else 5):
        x = 30 + i * (52 / (3 if pump == "rsd" else 4))
        d.ellipse([x - 5, 40, x + 5, 50], fill=(3, 169, 244) if i == n - 1 else (120, 122, 130))
    d.rectangle([34, 70, 78, 108], fill=(44, 46, 52))
    d.text((112, 20), device, font=font(20), fill=(240, 240, 240))
    d.text((112, 48), f"{tx[kind]} {n}", font=font(16, False), fill=(160, 164, 172))
    d.text((112, 76), f"{dec(value)} {tx['unit']}", font=font(30), fill=(90, 210, 120) if done else (255, 255, 255))
    path = WORK / f"pump_{pump}_{value}_{lang}.png"
    pic.save(path)
    return path


def packet(text, name):
    """A small label that travels over Wi-Fi."""
    f = font(17)
    w = int(f.getlength(text)) + 56
    pic = Image.new("RGBA", (w, 34), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    d.rounded_rectangle([0, 0, w - 1, 33], 17, fill=(3, 169, 244, 240))
    for r in (5, 10, 15):     # a small Wi-Fi sign
        d.arc([22 - r, 22 - r, 22 + r, 22 + r], 225, 315, fill=(255, 255, 255), width=2)
    d.ellipse([20, 20, 24, 24], fill=(255, 255, 255))
    d.text((42, 7), text, font=f, fill=(255, 255, 255))
    path = WORK / f"packet_{name}.png"
    pic.save(path)
    return path


def wifi_sign():
    pic = Image.new("RGBA", (70, 56), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    for r in (12, 24, 36):
        d.arc([35 - r, 50 - r, 35 + r, 50 + r], 225, 315, fill=(3, 169, 244, 255), width=6)
    d.ellipse([30, 45, 40, 55], fill=(3, 169, 244, 255))
    path = WORK / "wifi.png"
    pic.save(path)
    return path


def at(a, b, path, x, y, fade=True, blink=None):
    return {"a": a, "b": b, "path": path, "x": x, "y": y, "fade": fade, "blink": blink}


def travel(a, d, path, x0, y0, x1, y1):
    """A picture that goes from (x0, y0) to (x1, y1) in d seconds, from a."""
    p = f"clip((t-{a:.3f})/{d:.3f},0,1)"
    ease = f"({p})*({p})*(3-2*({p}))"
    return {"a": a, "b": a + d + 0.15, "path": path, "x": f"{x0}+({x1 - x0})*{ease}", "y": f"{y0}+({y1 - y0})*{ease}",
            "fade": True, "blink": None}


def ha_overlays(lang):
    """The pictures of the Home Assistant part: screen, card, pump, Wi-Fi."""
    tx, out = HA_TEXT[lang], []
    sc = lambda *a, **k: screen_picture(*a, scale=2, **k)
    card_xy, pump_xy = HA_CARD, HA_PUMP
    to_card = (HA_CARD[0] + 14, HA_CARD[1] + 110)
    card_to_pump = (HA_PUMP[0] + 150, HA_CARD[1] + 250)
    pump_in = (HA_PUMP[0] + 150, HA_PUMP[1] + 10)
    wifi = wifi_sign()
    # 1. the three results leave the device and land in reeftank
    a = CLOSE_END
    out.append(at(a + 1.0, a + 10.5, sc("NO2 ok", "0.05", "ppm sent", f"ha_s_no2_{lang}.png"), *HA_SCREEN))
    out.append(at(a + 1.0, a + 5.0, wifi, WIFI_FROM[0] - 20, WIFI_FROM[1] - 90, fade=False, blink=(0.6, 0.38)))
    for i, (txt, key) in enumerate((("I 0.06 ppm", "i"), ("NO3 5.0 ppm", "no3"), ("NO2 0.05 ppm", "no2"))):
        out.append(travel(a + 1.6 + i * 0.9, 1.3, packet(txt, key), WIFI_FROM[0], WIFI_FROM[1], *to_card))
    bounds = [a + 1.0, a + 2.9, a + 3.8, a + 4.7, a + 10.5]
    for rows in range(4):
        out.append(at(bounds[rows], bounds[rows + 1], ha_card(lang, rows, name=f"card_rows{rows}"), *card_xy,
                      fade=(rows in (0, 3))))
    # 2. ReefDose: the proposal comes back to the device, OK twice, the pump takes it
    for pump, a, ask, done, scr in (("rsd", WIFI_END, RSD_ASK, RSD_DONE, (("I ok sent", "0.06", "ppm -0.01 (0.07)", "OK: dose 2.1>2.5"),
                                                                       ("ReefDose 4 #1", "2.5", "2.1 > 2.5 mL/d", "OK = apply"),
                                                                       ("ReefDose 4 #1", "2.5", "mL/d applied", ""))),
                                    ("amd", RSD_END, AMD_ASK, AMD_DONE, (("NO3 ok sent", "5.0", "ppm -1.0 (6.0)", "OK: dose 20>22"),
                                                                         None,
                                                                         ("EVO 5 #2", "22.0", "mL/d applied", "")))):
        _, device, kind, n, now, new = PUMPS[pump]
        question = ha_card(lang, 0, pump, "", name=f"card_{pump}_ask")
        pressed = ha_card(lang, 0, pump, "press", name=f"card_{pump}_press")
        settled = ha_card(lang, 0, pump, "done", name=f"card_{pump}_done")
        sent = done - 2.2                  # the answer leaves: device or card
        out.append(at(a + 0.2, a + sent + (0.0 if pump == "rsd" else 0.0), question, *card_xy, fade=False) if pump == "amd"
                   else at(a + 0.2, a + done, question, *card_xy, fade=False))
        if pump == "amd":
            out.append(at(a + sent, a + done, pressed, *card_xy, fade=False))
        out.append(at(a + done, a + (12.5 if pump == "rsd" else 11.5), settled, *card_xy, fade=False))
        out.append(at(a + 0.2, a + done, ha_pump(lang, pump, now), *pump_xy))
        out.append(at(a + done, a + (12.5 if pump == "rsd" else 11.5), ha_pump(lang, pump, new, done=True), *pump_xy, fade=False))
        # the proposal comes back to the device
        out.append(travel(a + 0.5, 1.2, packet(f"{now} → {new}", f"{pump}_ask"), *to_card, *WIFI_FROM))
        first, second, last = scr
        if pump == "rsd":
            out.append(at(a + 0.0, a + ask, sc("NO2 ok", "0.05", "ppm sent", f"ha_s_no2_{lang}.png"), *HA_SCREEN, fade=False))
            out.append(at(a + ask, a + 4.2, sc(*first[:3], f"ha_s_{pump}_1.png", footer=first[3], alert=True), *HA_SCREEN, fade=False))
            out.append(at(a + 4.2, a + sent, sc(*second[:3], f"ha_s_{pump}_2.png", footer=second[3], alert=True), *HA_SCREEN, fade=False))
            out.append(at(a + sent, a + done, sc(*second[:3], f"ha_s_{pump}_3.png", footer="...", alert=False), *HA_SCREEN, fade=False))
            # the yes goes from the device to Home Assistant, then to the pump
            out.append(travel(a + sent, 1.0, packet("OK", f"{pump}_yes"), *WIFI_FROM, *to_card))
            out.append(travel(a + sent + 1.1, 1.0, packet(f"{new} {tx['unit']}", f"{pump}_set_{lang}"), *card_to_pump, *pump_in))
            out.append(at(a + done, a + 12.5, sc(*last[:3], f"ha_s_{pump}_4.png"), *HA_SCREEN, fade=False))
        else:
            out.append(at(a + 0.0, a + ask, sc(*first[:3], f"ha_s_{pump}_0.png", footer=first[3], alert=True), *HA_SCREEN, fade=False))
            out.append(at(a + ask, a + done, sc(*first[:3], f"ha_s_{pump}_1.png", footer=first[3], alert=True), *HA_SCREEN, fade=False))
            out.append(travel(a + sent + 0.2, 1.0, packet(f"{new} {tx['unit']}", f"{pump}_set_{lang}"), *card_to_pump, *pump_in))
            out.append(travel(a + sent + 1.0, 1.1, packet(new + " ✓", f"{pump}_told"), *to_card, *WIFI_FROM))
            out.append(at(a + done, a + 11.5, sc(*last[:3], f"ha_s_{pump}_4.png"), *HA_SCREEN, fade=True))
    # what travels is drawn over the card and the pump
    return [o for o in out if not isinstance(o["x"], str)] + [o for o in out if isinstance(o["x"], str)]


# ------------------------------------------------------------------ rendering


def build_renderer():
    exe = WORK / "render"
    src = Path(__file__).with_name("render.c")
    if not exe.exists() or exe.stat().st_mtime < src.stat().st_mtime:
        subprocess.run(["gcc", "-O3", "-march=native", "-ffast-math", "-o", str(exe), str(src), "-lm"], check=True)
    return exe


def render_scene(exe, scene_file, scene, name, t0, t1, texts):
    """One scene, drawn once and encoded once per language with its captions.

    texts: {language: (captions, screens)}. Returns the files, by language.
    """
    n = round((t1 - t0) * FPS)
    frames = WORK / f"frames_{name}.bin"
    write_frames(scene, [t0 + i / FPS for i in range(n)], frames)
    inputs, chain, ends = [], [], []
    n_in = 0
    if len(texts) > 1:
        chain.append(f"[0:v]split={len(texts)}" + "".join(f"[v{k}]" for k in range(len(texts))))
    for k, (lang, (lines, pictures)) in enumerate(texts.items()):
        last = f"v{k}" if len(texts) > 1 else "0:v"
        for i, (a, b, text) in enumerate(c for c in lines if c[0] < t1 and c[1] > t0):
            a, b = max(a, t0) - t0, min(b, t1) - t0
            textfile = WORK / f"caption_{name}_{lang}_{i}.txt"
            textfile.write_text(text, encoding="utf-8")
            fade = f"if(lt(t,{a + 0.25:.3f}),(t-{a:.3f})/0.25,if(gt(t,{b - 0.25:.3f}),({b:.3f}-t)/0.25,1))"
            chain.append(f"[{last}]drawtext=fontfile={FONT}:textfile={textfile}:fontsize=30:fontcolor=white:alpha='{fade}':"
                         f"box=1:boxcolor=black@0.55:boxborderw=14:x=(w-text_w)/2:y=h-78:enable='between(t,{a:.3f},{b:.3f})'[c{k}_{i}]")
            last = f"c{k}_{i}"
        for i, ov in enumerate(o for o in pictures if o["a"] < t1 and o["b"] > t0):
            fade_in, fade_out = ov["fade"] and ov["a"] >= t0, ov["fade"] and ov["b"] <= t1
            a, b = max(ov["a"], t0) - t0, min(ov["b"], t1) - t0
            n_in += 1
            if fade_in or fade_out:
                # looped, so that its opacity can change over time
                inputs += ["-loop", "1", "-framerate", str(FPS), "-t", f"{t1 - t0:.3f}", "-i", str(ov["path"])]
                fades = ([f"fade=t=in:st={a:.3f}:d=0.3:alpha=1"] if fade_in else []) + \
                        ([f"fade=t=out:st={b - 0.3:.3f}:d=0.3:alpha=1"] if fade_out else [])
                chain.append(f"[{n_in}:v]format=rgba,{','.join(fades)}[p{k}_{i}]")
                src = f"p{k}_{i}"
            else:
                inputs += ["-i", str(ov["path"])]
                src = f"{n_in}:v"
            # time in an expression is the time of the scene: the travels are given in video time
            x = str(ov["x"]).replace("(t-", f"(t+{t0:.3f}-") if isinstance(ov["x"], str) else ov["x"]
            y = str(ov["y"]).replace("(t-", f"(t+{t0:.3f}-") if isinstance(ov["y"], str) else ov["y"]
            enable = f"between(t,{a:.3f},{b:.3f})"
            if ov["blink"]:
                enable += f"*lt(mod(t-{a:.3f},{ov['blink'][0]}),{ov['blink'][1]})"
            chain.append(f"[{last}][{src}]overlay=x='{x}':y='{y}':eval=frame:enable='{enable}'[s{k}_{i}]")
            last = f"s{k}_{i}"
        ends.append((lang, last))
    cmd = ["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS), "-i", "-"] + inputs
    if chain:
        cmd += ["-filter_complex", ";".join(chain)]
    files = {}
    for lang, last in ends:
        files[lang] = WORK / f"scene_{name}_{lang}.mp4"
        cmd += ["-map", "0:v" if last == "0:v" else f"[{last}]", "-c:v", "libx264", "-crf", "18", "-preset", "veryfast",
                "-pix_fmt", "yuv420p", "-r", str(FPS), str(files[lang].with_suffix(".tmp.mp4"))]
    render = subprocess.Popen([str(exe), str(scene_file), str(frames), str(W), str(H)], stdout=subprocess.PIPE)
    code = subprocess.run(cmd, stdin=render.stdout).returncode
    if render.wait() != 0 or code != 0:
        raise SystemExit(f"scene {name} failed")
    # Renamed only once complete: a stopped run leaves no half file under the final name
    for path in files.values():
        path.with_suffix(".tmp.mp4").rename(path)
    return files


def small_frames(mp4):
    h = WEBP_W * H // W
    p = subprocess.Popen(["ffmpeg", "-v", "error", "-i", str(mp4), "-vf", f"fps={WEBP_FPS},scale={WEBP_W}:{h}:flags=lanczos",
                          "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)
    while data := p.stdout.read(WEBP_W * h * 3):
        yield Image.frombytes("RGB", (WEBP_W, h), data)
    if p.wait():
        raise SystemExit("ffmpeg failed")


def to_webp(mp4, webp, quality):
    """Not with ffmpeg: without regular key frames, slow fades leave traces of the old background."""
    frames = small_frames(mp4)
    tmp = webp.with_suffix(".tmp.webp")
    next(frames).save(tmp, save_all=True, append_images=frames, duration=round(1000 / WEBP_FPS), loop=0,
                      quality=quality, method=4, kmin=6, kmax=12, minimize_size=False)
    tmp.rename(webp)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--lang", nargs="+", choices=sorted(TEXT), default=["fr"], help="one video per language, all drawn in one pass")
    ap.add_argument("--stills", nargs="+", type=float, metavar="T", help="only these moments (seconds), as PNG")
    ap.add_argument("--scenes", nargs="+", metavar="NAME", help="only these scenes (kept files are reused for the others)")
    ap.add_argument("--out", default=str(ROOT / "reef-colorimeter-assembly-{lang}.mp4"), help="{lang} is replaced by the language")
    ap.add_argument("--webp", default=str(ROOT / "doc" / "img" / "video-{lang}.webp"),
                    help="animated WebP for the documentation ({lang} is replaced); empty: none")
    ap.add_argument("--quality", type=int, default=60, help="quality of the WebP")
    args = ap.parse_args()
    if not (WORK / "meshes.bin").exists():
        raise SystemExit("run first: freecadcmd tools/video/export_meshes.py")
    params, meshes = load_model()
    scene = build_scene(params, meshes)
    scene_file = WORK / "scene.bin"
    scene.write(scene_file)
    exe = build_renderer()

    if args.stills:
        frames = WORK / "frames_stills.bin"
        write_frames(scene, args.stills, frames)
        raw = subprocess.run([str(exe), str(scene_file), str(frames), str(W), str(H)], stdout=subprocess.PIPE, check=True).stdout
        for i, t in enumerate(args.stills):
            path = WORK / f"still_{t:05.1f}.png"
            Image.frombytes("RGB", (W, H), raw[i * W * H * 3:(i + 1) * W * H * 3]).save(path)
            print(path)
        return 0

    langs = list(dict.fromkeys(args.lang))
    if len(langs) > 1 and "{lang}" not in args.out:
        raise SystemExit("--out needs {lang} when several languages are asked")
    texts = {lang: (captions(lang), screens(lang)) for lang in langs}
    # Two scenes at a time: the renderer uses one core
    todo = [s for s in SCENES if not args.scenes or s[0] in args.scenes]
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(lambda s: render_scene(exe, scene_file, scene, s[0], s[1], s[2], texts), todo))
    for lang in langs:
        missing = [name for name, _, _ in SCENES if not (WORK / f"scene_{name}_{lang}.mp4").exists()]
        if missing:
            print(f"{lang}: scenes still to render before the video can be joined:", ", ".join(missing))
            continue
        listing = WORK / f"scenes_{lang}.txt"
        listing.write_text("".join(f"file '{WORK / f'scene_{name}_{lang}.mp4'}'\n" for name, _, _ in SCENES))
        out = Path(args.out.replace("{lang}", lang))
        tmp = out.with_suffix(".tmp.mp4")
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", str(listing), "-c", "copy",
                        "-movflags", "+faststart", str(tmp)], check=True)
        tmp.rename(out)
        print(out)
        if args.webp:
            webp = Path(args.webp.replace("{lang}", lang))
            to_webp(out, webp, args.quality)
            print(webp, round(webp.stat().st_size / 1e6, 1), "MB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
