"""Pictures of the model for the documentation: the top deck
(doc/img/top-deck-*.png), the sled switch (doc/img/sled-switch.png), the
board holder (doc/img/board-holder*.png) and the power modules on the lid
(doc/img/power-*.png).

    freecadcmd tools/render_top_deck.py        writes the meshes of the parts
    python3 tools/render_top_deck.py           draws the pictures (numpy, pillow)

Two steps: FreeCAD's own Python does not always have numpy and pillow.
CHAMBER_FCSTD names another model file, RENDER_OUT another folder for the pictures.
"""
import json
import os
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) if "__file__" in globals() else os.getcwd()
MESHES = os.path.join(tempfile.gettempdir(), "reef_colorimeter_top_deck_meshes.json")
PARTS = ["Hood", "Sled", "Hat", "BoardHolder", "BatteryTray", "TopDeck", "TopPanel", "BoardClamp", "RefBoard", "RefCamera",
         "UsbMount", "BoostTray", "RelayMount", "CableDuct", "RefUsbC", "RefBoost", "RefRelay", "PcbSocle", "RefPcb", "RefPanel"]
# Cells of the spreadsheet the pictures need, to place what is not printed
# (battery, charger board, reed switch, magnet) and to point at details
PARAMS = ["outer_y", "lens_z", "sw_x", "reed_depth", "reed_z0", "reed_l", "mag_y", "mag_d", "mag_t",
          "tray_x0", "tray_y0", "tray_x", "tray_y", "chg_x0", "chg_y0", "chg_pw", "chg_board_l", "chg_board_w",
          "cx", "cy", "lid_z", "bd_xc", "bd_y0", "bd_y1", "pcb_z", "pcb_top", "hold_h", "hold_x0", "hold_hw", "hold_y0",
          "hold_len", "post_in", "clamp_post", "pin_ya", "pin_yb", "ant_w", "ant_l", "usb_l", "stop_in", "clamp_z1",
          "board_w", "cam_hs", "cam_lead", "outer_x", "usbc_x", "usbz", "usbm_y0", "boost_x0", "boost_y0", "boost_l",
          "boost_w", "relay_x0", "relay_y0", "relay_l", "relay_w", "rly_xc", "led_hx", "led_hy", "cable_d", "dct_lx",
          "dct_rx", "dct_by", "dct_ty", "dct_tx", "dct_o", "chg_x", "deck_power", "snd_x", "snd_y",
          "pcb_x0", "pcb_y0", "pcb_w", "pcb_l", "pcb_hx0", "pcb_hx1", "pcb_hy0", "pcb_hy1", "pcbb_z",
          "ctl_cy", "ctl_x0", "ctl_w", "deck_z1", "enc_x", "open_x0", "scr_rim_t", "scr_clr", "oled096_pcb_w",
          "oled096_hole_px", "oled096_hole_py"]
# What the pictures of the board holder show: the holder, a piece of the lid under it,
# the board, its camera and the clamp. "@cut" = cut along the camera axis.
BOARD_VIEW = ["Hat", "BoardHolder", "BoardClamp", "RefBoard", "RefCamera"]

try:
    import FreeCAD as App
except ImportError:
    App = None

if App is not None:
    import Part

    doc = App.openDocument(os.environ.get("CHAMBER_FCSTD", os.path.join(ROOT, "cad", "reef_colorimeter_chamber.FCStd")))
    sheet = doc.getObject("Params")
    g = lambda name: float(sheet.get(name))
    out = {"parts": {}, "params": {name: g(name) for name in PARAMS}}

    def mesh(shape, step=0.4):
        verts, faces = shape.tessellate(step)
        return {"v": [[round(c, 2) for c in (v.x, v.y, v.z)] for v in verts], "f": [list(f) for f in faces]}

    for name in PARTS:
        obj = doc.getObject(name)
        if obj is not None:
            out["parts"][name] = mesh(obj.Shape, 0.25 if name in ("CableDuct", "RelayMount", "UsbMount") else 0.4)
    # around the board holder: a piece of the lid, whole and cut along the camera axis
    x0, y0, z0 = g("hold_x0") - 9, g("hold_y0") - 9, g("lid_z")
    lx, ly, lz = 2 * g("hold_hw") + 18, g("hold_len") + 18, 40
    whole = Part.makeBox(lx, ly, lz, App.Vector(x0, y0, z0))
    half = Part.makeBox(g("cx") - x0, ly, lz, App.Vector(x0, y0, z0))
    for name in BOARD_VIEW:
        obj = doc.getObject(name)
        if obj is None:
            continue
        if name == "Hat":
            out["parts"]["Lid"] = mesh(obj.Shape.common(whole), 0.2)
        solids = obj.Shape.Solids
        cut = [s.common(half) for s in solids]
        out["parts"][("Lid" if name == "Hat" else name) + "@cut"] = mesh(Part.makeCompound([c for c in cut if c.Volume > 1e-6]), 0.15)
        if name != "Hat":
            out["parts"][name + "@fine"] = mesh(obj.Shape, 0.15)
    with open(MESHES, "w") as f:
        json.dump(out, f)
    print("meshes written to", MESHES)
    os._exit(0)

import numpy as np
from PIL import Image, ImageDraw, ImageFont

COLOURS = {"Hood": (86, 88, 94), "Sled": (70, 104, 138), "Hat": (150, 150, 150), "BoardHolder": (60, 60, 60),
           "BatteryTray": (60, 60, 60), "TopDeck": (104, 116, 132), "TopPanel": (52, 122, 186),
           "battery": (176, 184, 196), "charger": (40, 92, 170), "socket": (200, 200, 205),
           "reed": (190, 226, 196), "magnet": (214, 214, 220),
           "Lid": (200, 200, 200), "BoardClamp": (226, 138, 48), "RefBoard": (52, 138, 92), "RefCamera": (58, 58, 66),
           "UsbMount": (60, 60, 60), "BoostTray": (60, 60, 60), "RelayMount": (60, 60, 60), "CableDuct": (84, 84, 92),
           "RefUsbC": (40, 40, 44), "RefBoost": (46, 96, 168), "RefRelay": (52, 110, 200), "PcbSocle": (70, 70, 76),
           "RefPcb": (40, 120, 80), "RefPanel": (40, 140, 90)}
# in its own pictures the board holder is drawn lighter than it is printed, to show its shapes
BOARD_COLOURS = dict(COLOURS, BoardHolder=(122, 130, 146))
W, H = 1000, 720
FONT = os.path.join(ROOT, "cad", "fonts", "DejaVuSans-Bold.ttf")
data = json.load(open(MESHES))
P = data["params"]
meshes = {name: (np.array(m["v"], dtype=float), np.array(m["f"])) for name, m in data["parts"].items()}


def box(x, y, z, dx, dy, dz):
    """A box as (vertices, triangles)."""
    v = np.array([[x + i * dx, y + j * dy, z + k * dz] for i in (0, 1) for j in (0, 1) for k in (0, 1)], dtype=float)
    f = np.array([[0, 1, 3], [0, 3, 2], [4, 6, 7], [4, 7, 5], [0, 4, 5], [0, 5, 1],
                  [2, 3, 7], [2, 7, 6], [0, 2, 6], [0, 6, 4], [1, 5, 7], [1, 7, 3]])
    return v, f


def cylinder(x, y, z, r, h, n=28):
    """A cylinder standing along Z."""
    ang = np.linspace(0, 2 * np.pi, n, endpoint=False)
    ring = np.stack([x + r * np.cos(ang), y + r * np.sin(ang)], axis=1)
    v = np.vstack([np.column_stack([ring, np.full(n, z)]), np.column_stack([ring, np.full(n, z + h)]),
                   [[x, y, z], [x, y, z + h]]])
    f = []
    for i in range(n):
        j = (i + 1) % n
        f += [[i, j, n + j], [i, n + j, n + i], [2 * n, j, i], [2 * n + 1, n + i, n + j]]
    return v, np.array(f)


# What is not printed, shown in place
meshes["battery"] = box(P["tray_x0"] + P["tray_x"] / 2 - 17.5, P["tray_y0"] + P["tray_y"] / 2 - 26, P["lens_z"], 35, 52, 10)
if "chg_x0" in P:
    cx0 = P["chg_x0"] + (P["chg_pw"] - P["chg_board_w"]) / 2
    meshes["charger"] = box(cx0, P["outer_y"] - P["chg_board_l"], P["lens_z"], P["chg_board_w"], P["chg_board_l"], 1.6)
    # its USB-C socket sticks out a little past the board, and past the back face of the hat
    meshes["socket"] = box(cx0 + P["chg_board_w"] / 2 - 4.5, P["outer_y"] - 6.5, P["lens_z"] + 1.6, 9, 7.3, 3.2)
# the glass of the reed switch: 3 mm are left at each end of its pocket for the leads
REED = (P["sw_x"], P["outer_y"] - P["reed_depth"] + 1.1, P["reed_z0"] + 3.0)
meshes["reed"] = cylinder(REED[0], REED[1], REED[2], 1.1, P["reed_l"] - 6.0)
meshes["magnet"] = cylinder(P["sw_x"], P["mag_y"], 0.2, P["mag_d"] / 2, P["mag_t"])


def render(names, view, lift=None, skip_top=(), window=None, size=(W, H), colours=COLOURS):
    """Small z-buffer renderer: orthographic view, flat shading, dark outlines.

    names: what is drawn; view: (elevation, azimuth) of the eye in degrees;
    window: (point, width in mm) to look at a detail, else everything fits.
    Returns the picture and the function that gives the pixel of a point.
    """
    lift = lift or {}
    w, h = size
    e, a = np.radians(view[0]), np.radians(view[1])
    # view axes: right, up, towards the viewer
    fwd = np.array([np.cos(e) * np.cos(a), np.cos(e) * np.sin(a), np.sin(e)])
    right = np.cross([0, 0, 1], fwd)
    right /= np.linalg.norm(right)
    up = np.cross(fwd, right)
    light = fwd * 0.6 + up * 0.6 + right * 0.5
    light /= np.linalg.norm(light)
    tris, cols, ids = [], [], []
    for k, name in enumerate(n for n in names if n in meshes):
        v, f = meshes[name]
        tri = v[f]
        if name in skip_top:
            # cut-away: the top slab of the part is left out
            zmax = v[:, 2].max()
            tri = tri[tri[:, :, 2].min(axis=1) < zmax - 3.0]
        tri = tri.copy()
        tri[:, :, 2] += lift.get(name, 0)
        n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        shade = 0.45 + 0.55 * np.abs(n @ light)
        tris.append(tri)
        cols.append(np.array(colours[name.split("@")[0]])[None, :] * shade[:, None])
        ids.append(np.full(len(tri), k + 1))
    tri, col, pid = np.vstack(tris), np.vstack(cols), np.concatenate(ids)
    x, y, z = tri @ right, tri @ up, tri @ fwd
    if window:
        centre, width = np.array(window[0], dtype=float), window[1]
        scale, xc, yc = w / width, centre @ right, centre @ up
    else:
        scale = min((w - 60) / (x.max() - x.min()), (h - 60) / (y.max() - y.min()))
        xc, yc = (x.max() + x.min()) / 2, (y.max() + y.min()) / 2
    px = (x - xc) * scale + w / 2
    py = h / 2 - (y - yc) * scale
    depth = np.full((h, w), -1e9)
    img = np.full((h, w, 3), 255.0)
    part = np.zeros((h, w), dtype=int)
    for i in range(len(tri)):
        xs, ys = px[i], py[i]
        x0, x1 = int(max(np.floor(xs.min()), 0)), int(min(np.ceil(xs.max()), w - 1))
        y0, y1 = int(max(np.floor(ys.min()), 0)), int(min(np.ceil(ys.max()), h - 1))
        if x1 < x0 or y1 < y0:
            continue
        den = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
        if abs(den) < 1e-9:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        w0 = ((ys[1] - ys[2]) * (gx - xs[2]) + (xs[2] - xs[1]) * (gy - ys[2])) / den
        w1 = ((ys[2] - ys[0]) * (gx - xs[2]) + (xs[0] - xs[2]) * (gy - ys[2])) / den
        w2 = 1 - w0 - w1
        zz = w0 * z[i, 0] + w1 * z[i, 1] + w2 * z[i, 2]
        sub = depth[y0:y1 + 1, x0:x1 + 1]
        hit = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6) & (zz > sub)
        sub[hit] = zz[hit]
        img[y0:y1 + 1, x0:x1 + 1][hit] = col[i]
        part[y0:y1 + 1, x0:x1 + 1][hit] = pid[i]
    # outlines where the depth jumps or the part changes
    edge = np.zeros((h, w), dtype=bool)
    for dy, dx in ((0, 1), (1, 0)):
        d = np.abs(depth - np.roll(depth, (dy, dx), axis=(0, 1))) > 1.2
        edge |= d | (part != np.roll(part, (dy, dx), axis=(0, 1)))
    img[edge & (part > 0)] *= 0.35

    def pixel(point):
        q = np.array(point, dtype=float)
        return (q @ right - xc) * scale + w / 2, h / 2 - (q @ up - yc) * scale

    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)), pixel


def label(picture, at, number, offset):
    """A numbered tag with a line to the point it names (the legend is in the guide)."""
    d = ImageDraw.Draw(picture)
    font = ImageFont.truetype(FONT, 22)
    x, y = at
    tx, ty = x + offset[0], y + offset[1]
    d.line([(x, y), (tx, ty)], fill=(200, 40, 40), width=3)
    d.ellipse([x - 4, y - 4, x + 4, y + 4], fill=(200, 40, 40))
    d.ellipse([tx - 17, ty - 17, tx + 17, ty + 17], fill=(255, 255, 255), outline=(200, 40, 40), width=3)
    d.text((tx, ty), str(number), font=font, fill=(200, 40, 40), anchor="mm")


outdir = os.environ.get("RENDER_OUT", os.path.join(ROOT, "doc", "img"))
os.makedirs(outdir, exist_ok=True)

DECK = ["Hat", "BoardHolder", "BatteryTray", "TopDeck", "TopPanel"]
POWER = ["UsbMount", "BoostTray", "RelayMount", "CableDuct", "RefUsbC", "RefBoost", "RefRelay"]
if "RefPanel" in meshes:
    DECK.append("RefPanel")
if P.get("deck_power") == 1:
    DECK += POWER
elif P.get("deck_power") == 2:
    DECK += ["UsbMount", "RefUsbC", "PcbSocle", "RefPcb"]
for name, names, lift, view, skip in (
        ("top-deck-assembled", DECK, {}, (38, -118), ()),
        ("top-deck-exploded", DECK, {"TopDeck": 50, "TopPanel": 85, "RefPanel": 85}, (30, -118), ()),
        ("top-deck-inside", DECK + ["battery", "charger", "socket", "BoardClamp", "RefBoard"], {}, (62, -100),
         ("TopDeck",))):
    render(names, view, lift, skip)[0].save(os.path.join(outdir, name + ".png"))
    print("wrote", name)

# The panel with the screen and the rotary encoder, seen from underneath: 1 = posts of
# the screen board (M2 x 4 screws), 2 = screen board, 3 = rotary encoder, 4 = ring of
# its anti-rotation lug, around the hole of its bushing.
if "RefPanel" in meshes:
    z = P["deck_z1"]
    wx = P["open_x0"] + 3 + P["scr_rim_t"] + P["scr_clr"] + P["oled096_pcb_w"] / 2
    centre = (P["ctl_x0"] + P["ctl_w"] / 2, P["ctl_cy"], z)
    sheet = Image.new("RGB", (W, 520), (255, 255, 255))
    alone, at = render(["TopPanel"], (-62, -100), window=(centre, 130), size=(W // 2, 520))
    label(alone, at((wx - P["oled096_hole_px"] / 2, P["ctl_cy"] - P["oled096_hole_py"] / 2, z - 1)), 1, (-40, 90))
    label(alone, at((P["enc_x"] + 6, P["ctl_cy"], z)), 4, (60, 90))
    sheet.paste(alone, (0, 0))
    mounted, at = render(["TopPanel", "RefPanel"], (-62, -100), window=(centre, 130), size=(W // 2, 520))
    label(mounted, at((wx, P["ctl_cy"], z - 3)), 2, (-40, 100))
    label(mounted, at((P["enc_x"], P["ctl_cy"], z - 8)), 3, (60, 100))
    sheet.paste(mounted, (W // 2, 0))
    ImageDraw.Draw(sheet).line([(W // 2, 20), (W // 2, 500)], fill=(190, 190, 190), width=2)
    sheet.save(os.path.join(outdir, "panel-knob.png"))
    print("wrote panel-knob")

# Sled switch, seen from behind and from below: the whole back wall on the
# left, the bottom of it on the right. 1 = reed switch, 2 = groove of its
# wires, 3 = magnet under the sled floor.
BACK = ["Hood", "Sled", "Hat", "reed", "magnet"]
half = (W // 2, H)
whole, at = render(BACK, (-24, 68), size=half)
label(whole, at((P["sw_x"], P["outer_y"], P["reed_z0"] + P["reed_l"] / 2)), 1, (-70, -40))
label(whole, at((P["sw_x"], P["outer_y"], P["lens_z"] * 0.62)), 2, (-70, 0))
label(whole, at((P["sw_x"], P["mag_y"], 0)), 3, (70, 30))
detail, at = render(BACK, (-34, 62), window=((P["sw_x"], P["outer_y"] - 6, 9), 62), size=half)
label(detail, at((P["sw_x"], P["outer_y"], P["reed_z0"] + P["reed_l"] * 0.55)), 1, (-90, -30))
label(detail, at((P["sw_x"], P["outer_y"], P["reed_z0"] + P["reed_l"] + 9)), 2, (90, -20))
label(detail, at((P["sw_x"], P["mag_y"], 0)), 3, (95, 40))
sheet = Image.new("RGB", (W, H), (255, 255, 255))
sheet.paste(whole, (0, 0))
sheet.paste(detail, (W // 2, 0))
ImageDraw.Draw(sheet).line([(W // 2, 20), (W // 2, H - 20)], fill=(190, 190, 190), width=2)
sheet.save(os.path.join(outdir, "sled-switch.png"))
print("wrote sled-switch")


# Board holder. Left: the holder on the lid. 1 = hooks over the antenna, 2 = camera
# pocket and seat, 3 = faces the shield and the USB sockets rest on, 4 = front stops,
# 5 = back stops, 6 = posts of the clamp, 7 = locating pins. Right: the board in
# place, pins up, and the clamp (8) screwed over its USB end.
if "BoardHolder@fine" in meshes:
    z = P["lens_z"]
    xc, x_in = P["bd_xc"], P["ant_w"] / 2
    pad = z + P["hold_h"]
    centre = (xc, P["hold_y0"] + P["hold_len"] / 2, z + 3)
    view = (46, -62)
    alone, at = render(["Lid", "BoardHolder@fine"], view, window=(centre, 86), size=half, colours=BOARD_COLOURS)
    label(alone, at((xc + x_in - 0.4, P["bd_y0"] - P["ant_l"] + 2, P["pcb_z"] + 3.6)), 1, (70, 50))
    label(alone, at((P["cx"] - P["cam_hs"] - 0.6, P["cy"] + 2, pad)), 2, (-140, -75))
    label(alone, at((xc - 6.5, P["bd_y0"] + 3.5, pad)), 3, (-110, 70))
    label(alone, at((xc - 8, P["bd_y1"] - 3, pad)), 3, (-110, -110))
    label(alone, at((xc - x_in - 2.5, P["bd_y0"] - 1.4, P["pcb_z"] + 0.8)), 4, (-95, -45))
    label(alone, at((xc + P["stop_in"] + 0.9, P["bd_y1"] + 1.6, P["pcb_top"] + 0.6)), 5, (-10, -130))
    label(alone, at((xc + P["post_in"] + P["clamp_post"] / 2 + 1.5, P["bd_y1"] + 6.5, P["pcb_top"] + 1.5)), 6, (40, -80))
    label(alone, at((xc, P["pin_ya"], pad)), 7, (110, 130))
    label(alone, at((xc, P["pin_yb"], pad)), 7, (150, 60))
    mounted, at = render(["Lid", "BoardHolder@fine", "RefBoard@fine", "RefCamera@fine", "BoardClamp@fine"], view,
                         window=(centre, 86), size=half, colours=BOARD_COLOURS)
    label(mounted, at((xc - 4, P["bd_y1"] + 3, P["clamp_z1"])), 8, (-150, -90))
    label(mounted, at((xc + x_in - 0.4, P["bd_y0"] - P["ant_l"] + 2, P["pcb_z"] + 3.6)), 1, (70, 50))
    sheet = Image.new("RGB", (W, H), (255, 255, 255))
    sheet.paste(alone, (0, 0))
    sheet.paste(mounted, (W // 2, 0))
    ImageDraw.Draw(sheet).line([(W // 2, 20), (W // 2, H - 20)], fill=(190, 190, 190), width=2)
    sheet.save(os.path.join(outdir, "board-holder.png"))
    print("wrote board-holder")

    # The same, cut along the camera axis and seen from the side: antenna end on the
    # left, USB end on the right. 1 = hook, 2 = camera on its seat, 3 = lens in the hole
    # of the lid, 4 = shield on its face, 5 = USB socket on its face, 6 = lip of the clamp,
    # 7 = locating pins.
    cut = ["Lid@cut", "BoardHolder@cut", "RefBoard@cut", "RefCamera@cut", "BoardClamp@cut"]
    side_view, at = render(cut, (8, 0), window=((P["cx"], P["hold_y0"] + P["hold_len"] / 2, z + 5.5), 82), size=(W, 420),
                           colours=BOARD_COLOURS)
    x = P["cx"]
    label(side_view, at((xc - x_in + 0.6, P["bd_y0"] - P["ant_l"] + 2, P["pcb_z"] + 2.4)), 1, (-50, -80))
    label(side_view, at((x, P["cy"] - 2.5, pad - 1.5)), 2, (-70, 150))
    label(side_view, at((x, P["cy"], P["lid_z"] + 1.2)), 3, (70, 60))
    label(side_view, at((x, P["bd_y0"] + 5, pad + 1.2)), 4, (-150, 120))
    label(side_view, at((x - 3, P["bd_y1"] - 3, pad + 1.6)), 5, (-110, 130))
    label(side_view, at((x, P["bd_y1"] - 0.6, P["clamp_z1"] - 1)), 6, (-40, -100))
    label(side_view, at((x, P["pin_yb"], z - 1.5)), 7, (40, 100))
    side_view.save(os.path.join(outdir, "board-holder-section.png"))
    print("wrote board-holder-section")


# Power modules on the lid, deck removed. Left: seen from above, with the wires:
# orange = battery side (3.7 V), red = 5 V, yellow = LED strip, blue = signal of the
# relay; each colour is a pair of wires (+ and GND) except the signal. 1 = USB-C
# port (the socket of the charger board, or a panel socket), 2 = charger board, 3 = battery, 4 = step-up board, 5 = relay board,
# 6 = cable duct, 7 = hole of the LED wires, 8 = camera board.
# Right: the same in perspective (the hole of the LED wires is behind the relay).
if "BoostTray" in meshes:
    LIDVIEW = ["Hat", "BoardHolder", "BatteryTray", "BoardClamp", "RefBoard", "battery", "charger", "socket"] + POWER
    z = P["lens_z"]
    centre = (P["outer_x"] / 2, P["outer_y"] / 2 + 2, z)
    top, at = render(LIDVIEW, (89.9, -90), window=(centre, 170), size=(W, 820))
    d = ImageDraw.Draw(top)

    def wire(points, colour, width=5, dash=False):
        pts = [at((x, y, z + 6)) for x, y in points]
        if not dash:
            d.line(pts, fill=colour, width=width, joint="curve")
            return
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            n = max(1, int(((x1 - x0) ** 2 + (y1 - y0) ** 2) ** 0.5 // 12))
            for k in range(0, n, 2):
                a, b = k / n, min(1.0, (k + 1) / n)
                d.line([(x0 + (x1 - x0) * a, y0 + (y1 - y0) * a), (x0 + (x1 - x0) * b, y0 + (y1 - y0) * b)],
                       fill=colour, width=width)

    ORANGE, RED, YELLOW, BLUE = (236, 140, 30), (210, 40, 40), (232, 200, 30), (40, 110, 220)
    lx = P["dct_lx"] + P["dct_o"] / 2
    rx = P["dct_rx"] + P["dct_o"] / 2
    by = P["dct_by"] + P["dct_o"] / 2
    ty = P["dct_ty"] + P["dct_o"] / 2
    chg_y = P["outer_y"] - P["chg_board_l"]
    bmid = P["boost_y0"] + P["boost_w"] / 2
    panel = "UsbMount" in meshes
    if panel:
        # USB-C panel socket -> input of the charger board
        wire([(P["usbc_x"], P["usbm_y0"] + 6), (P["chg_x"] + 6, P["usbm_y0"] + 6), (P["chg_x"], P["outer_y"] - 5)], RED)
    # output of the charger board -> step-up board, through the duct
    wire([(P["chg_x"], chg_y + 3), (P["dct_tx"] + 2, ty), (lx - 0.8, ty), (lx - 0.8, by - 0.8), (P["boost_x0"] + 3, by - 0.8),
          (P["boost_x0"] + 3, bmid)], ORANGE)
    # 5 V: step-up board -> camera board (pins at the USB end) and -> relay board
    bx1 = P["boost_x0"] + P["boost_l"] - 3
    wire([(bx1, bmid), (bx1, by + 0.8), (lx + 0.8, by + 0.8), (lx + 0.8, P["bd_y1"] - 4), (P["bd_xc"] - 12.7, P["bd_y1"] - 4)],
         RED)
    wire([(bx1, bmid), (bx1, by), (rx, by), (rx, P["relay_y0"] + 2), (P["rly_xc"], P["relay_y0"] + 2)], RED)
    # relay contact -> LED strip, through the lid
    wire([(P["rly_xc"], P["relay_y0"] + P["relay_l"] - 2), (P["led_hx"], P["led_hy"])], YELLOW)
    # signal of the light: a pin of the camera board -> input of the relay board
    wire([(P["bd_xc"] + 12.7, P["bd_y0"] + 20), (P["rly_xc"] + 2.5, P["relay_y0"] + 2)], BLUE, width=4, dash=True)
    if panel:
        label(top, at((P["usbc_x"], P["outer_y"] - 4, z + 8)), 1, (95, 45))
    else:
        label(top, at((P["chg_x"], P["outer_y"] - 2, z + 3)), 1, (110, -20))
    label(top, at((P["chg_x"], P["outer_y"] - 14, z + 2)), 2, (-60, -60))
    label(top, at((P["tray_x0"] + P["tray_x"] / 2, P["tray_y0"] + P["tray_y"] / 2, z + 10)), 3, (-70, 0))
    label(top, at((P["boost_x0"] + P["boost_l"] / 2, bmid, z + 7)), 4, (0, 80))
    label(top, at((P["rly_xc"], P["relay_y0"] + P["relay_l"] / 2, z + 22)), 5, (90, 0))
    label(top, at((lx, (by + ty) / 2, z + 6)), 6, (-60, 40))
    label(top, at((rx, (by + P["relay_y0"]) / 2, z + 6)), 6, (90, 30))
    label(top, at((P["led_hx"], P["led_hy"], z)), 7, (90, -40))
    label(top, at((P["bd_xc"], P["bd_y0"] + 30, z + 10)), 8, (90, 60))
    top.save(os.path.join(outdir, "power-layout.png"))
    print("wrote power-layout")
    persp, at = render(LIDVIEW, (44, -66), window=(centre, 175), size=(W, 720))
    if panel:
        label(persp, at((P["usbc_x"] - 4, P["outer_y"] - 2, P["usbz"])), 1, (-130, 30))
    else:
        label(persp, at((P["chg_x"], P["outer_y"], z + 3)), 1, (110, 30))
    label(persp, at((P["boost_x0"] + 6, bmid, z + 7)), 4, (-80, 70))
    label(persp, at((P["rly_xc"] + 4, P["relay_y0"] + 14, z + 22)), 5, (110, -30))
    label(persp, at((lx, (by + ty) / 2, z + 6)), 6, (-90, 50))
    label(persp, at((rx, (by + P["relay_y0"]) / 2, z + 6)), 6, (110, 40))
    persp.save(os.path.join(outdir, "power-modules.png"))
    print("wrote power-modules")


# The power board of pcb/ (a model generated with deck_power = 2). Left: the socle
# alone on the lid, around the board holder; right: the camera board, the power
# board plugged on its pins and screwed on the posts. 1 = posts, 2 = power board,
# 3 = USB-C socket, 4 = battery.
if "PcbSocle" in meshes:
    z = P["lens_z"]
    centre = (P["outer_x"] / 2 - 4, P["outer_y"] / 2 + 6, z + 8)
    base = ["Hat", "BoardHolder", "BatteryTray", "BoardClamp", "RefBoard", "battery", "UsbMount", "RefUsbC"]
    alone, at = render(base + ["PcbSocle"], (40, -66), window=(centre, 150), size=half)
    for k, (x, y) in enumerate(((P["pcb_hx0"], P["pcb_hy0"]), (P["pcb_hx1"], P["pcb_hy0"]))):
        label(alone, at((x, y, P["pcbb_z"] - 4)), 1, ((-70, 70), (60, 70))[k])
    label(alone, at((P["usbc_x"], P["outer_y"], P["usbz"])), 3, (-70, -60))
    label(alone, at((P["tray_x0"] + 18, P["tray_y0"] + 25, z + 10)), 4, (-60, 80))
    mounted, at = render(base + ["PcbSocle", "RefPcb"], (40, -66), window=(centre, 150), size=half)
    label(mounted, at((P["pcb_x0"] + P["pcb_w"] / 2, P["pcb_y0"] + P["pcb_l"] / 2, P["pcbb_z"] + 1.6)), 2, (70, 90))
    sheet = Image.new("RGB", (W, H), (255, 255, 255))
    sheet.paste(alone, (0, 0))
    sheet.paste(mounted, (W // 2, 0))
    ImageDraw.Draw(sheet).line([(W // 2, 20), (W // 2, H - 20)], fill=(190, 190, 190), width=2)
    sheet.save(os.path.join(outdir, "power-board-socle.png"))
    print("wrote power-board-socle")
