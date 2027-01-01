# -*- coding: utf-8 -*-
"""
Sanity checks for the generated chamber model.

Run:
    freecadcmd cad/validate_chamber.py            # checks cad/reef_colorimeter_chamber.FCStd
    CHAMBER_FCSTD=/path/to/file.FCStd freecadcmd cad/validate_chamber.py
    CHAMBER_VARIANTS=0 freecadcmd cad/validate_chamber.py     # the model as it is, without check 8

Checks:
  1. every part is one valid solid with a positive volume
  2. no two parts overlap (touching faces are fine)
  3. parts that must touch really do touch (stack is closed, no air gap)
  4. the loaded sled (floor + door + plate + vial) can be pulled out and pushed in
     without hitting the fixed parts, and it blocks when moved sideways or upwards
  5. in print orientation no part has a flat overhang wider than a small bridge
  6. the sled switch, when the model has it: pockets open where they should, the
     wall behind the reed switch stays closed, the magnet sits under the reed
  7. the camera board in its holder: it rests on the holder, its camera sits in the
     pocket, nothing but the clamp has to be removed to take it out, it cannot move
     once clamped, it can be folded down into place with its memory card in, and a
     USB plug reaches each socket
  8. changing spreadsheet parameters rebuilds a valid model (parametric test)
Exit status is non-zero when a check fails.
"""
import math
import os
import sys

import FreeCAD as App
import Part

PARTS = ["Hood", "Sled", "PlateVial", "PlateRedSea", "PlateColombo", "Diffuser", "Hat", "BoardHolder",
         "TopDeck", "TopPanel", "BatteryTray", "BoardClamp", "UsbMount", "BoostTray", "RelayMount", "CableDuct",
         "PcbSocle"]
POWER = ["UsbMount", "BoostTray", "RelayMount", "CableDuct", "PcbSocle"]
# the plates occupy the same place (only one is used at a time): they may overlap each other
PLATES = {"PlateVial", "PlateRedSea", "PlateColombo"}
NO_OVERLAP = [(a, b) for i, a in enumerate(PARTS) for b in PARTS[i + 1:] if not {a, b} <= PLATES]
# parts that an option of the generator can leave out (deck_battery = 0)
OPTIONAL = {"BatteryTray"} | set(POWER)
# pairs that must be in contact (shortest distance ~ 0) so the stack is closed
MUST_TOUCH = [("Hood", "Diffuser"), ("Hood", "Hat"), ("Diffuser", "Hat"), ("Hat", "BoardHolder"),
              ("Hat", "TopDeck"), ("TopDeck", "TopPanel"), ("Hat", "BatteryTray"),
              ("Hat", "UsbMount"), ("Hat", "BoostTray"), ("Hat", "RelayMount"), ("Hat", "CableDuct"), ("Hat", "PcbSocle"),
              ("Hood", "Sled"), ("Sled", "PlateVial"), ("Sled", "PlateRedSea"), ("Sled", "PlateColombo")]
# parts printed upside down (same list as in generate_chamber.py)
PRINT_FLIPPED = ("Hood", "Hat", "TopDeck", "TopPanel", "BoardClamp")
# parts printed lying on their back face (+Y face on the bed)
PRINT_ON_BACK = ("UsbMount",)
# widest flat overhang accepted without support, in mm (a short bridge)
MAX_BRIDGE = 3.0
# the same for the flat top of a closed pocket, held all around its outline
MAX_CAP = 12.0

failures = []


def fail(msg):
    failures.append(msg)
    print("FAIL:", msg)
    sys.stdout.flush()


def ok(msg):
    print("ok:  ", msg)
    sys.stdout.flush()


def refresh(doc):
    # plain recompute on purpose: this is what a user does after editing a cell
    doc.recompute()
    doc.recompute()


def check_geometry(doc, label):
    before = len(failures)
    shapes = {}
    for n in PARTS:
        obj = doc.getObject(n)
        if obj is None:
            if n not in OPTIONAL:
                fail("[%s] missing part %s" % (label, n))
            continue
        s = obj.Shape
        shapes[n] = s
        if not s.isValid():
            fail("[%s] %s is not a valid shape" % (label, n))
        elif len(s.Solids) != 1:
            fail("[%s] %s has %d solids (expected 1)" % (label, n, len(s.Solids)))
        elif s.Volume <= 0:
            fail("[%s] %s has no volume" % (label, n))
    for a, b in NO_OVERLAP:
        if a in shapes and b in shapes:
            v = shapes[a].common(shapes[b]).Volume
            if v > 1e-3:
                fail("[%s] %s and %s overlap by %.3f mm3" % (label, a, b, v))
    for a, b in MUST_TOUCH:
        if a in shapes and b in shapes:
            d = shapes[a].distToShape(shapes[b])[0]
            if d > 1e-3:
                fail("[%s] %s and %s are %.3f mm apart (should touch)" % (label, a, b, d))
    if len(failures) == before:
        ok("[%s] %d valid single solids, no overlaps, stack closed" % (label, len(shapes)))
    return shapes


def vial_shape(sh):
    """Envelope of the vial standing in its recess (cone from base to top diameter)."""
    g = lambda n: float(sh.get(n))
    r1, r2, h = g("vial_d") / 2, g("vial_top_d") / 2, g("vial_h")
    base = App.Vector(g("cx"), g("cy"), g("z_ref") - g("vial_depth"))
    if abs(r1 - r2) < 1e-6:
        return Part.makeCylinder(r1, h, base)
    return Part.makeCone(r1, r2, h, base)


def hits(moving, fixed, shift):
    """Volume shared by the moving shapes, translated by 'shift', and the fixed ones."""
    worst = 0.0
    for m in moving:
        mm = m.copy()
        mm.translate(shift)
        for f in fixed:
            if not mm.BoundBox.intersect(f.BoundBox):
                continue
            worst = max(worst, mm.common(f).Volume)
    return worst


def check_sled_motion(sh, shapes, label):
    """The loaded sled must slide out along -Y freely, and only along -Y."""
    before = len(failures)
    g = lambda n: float(sh.get(n))
    vial = vial_shape(sh)
    fixed = [shapes[n] for n in ("Hood", "Diffuser", "Hat")]
    moving = [shapes["Sled"], shapes["PlateVial"], vial]

    # the vial must not sit inside the plate or the sled (it stands in the recess)
    for n in ("PlateVial", "Sled"):
        if vial.common(shapes[n]).Volume > 1e-3:
            fail("[%s] the vial overlaps %s" % (label, n))
    # the vial must stand on the bottom of its recess
    if vial.distToShape(shapes["PlateVial"])[0] > 1e-3:
        fail("[%s] the vial does not rest on the plate" % label)

    travel = g("outer_y") + 10.0
    d, step = 0.0, 4.0
    while d <= travel:
        v = hits(moving, fixed, App.Vector(0, -d, 0))
        if v > 1e-3:
            fail("[%s] loaded sled hits the fixed parts when pulled out by %.0f mm (%.1f mm3)" % (label, d, v))
            break
        d += step
    # the same with a calibration plate instead of the vial
    for n in ("PlateRedSea", "PlateColombo"):
        d = 0.0
        while d <= travel:
            if hits([shapes[n]], fixed, App.Vector(0, -d, 0)) > 1e-3:
                fail("[%s] %s hits the fixed parts when pulled out by %.0f mm" % (label, n, d))
                break
            d += step

    # it must be blocked in the other directions: pushed further in, sideways, upwards
    for name, shift in (("pushed further in", App.Vector(0, 1.0, 0)),
                        ("moved to +X", App.Vector(1.0, 0, 0)),
                        ("moved to -X", App.Vector(-1.0, 0, 0)),
                        ("lifted", App.Vector(0, 0, 1.0))):
        if hits([shapes["Sled"]], fixed, shift) < 1e-3:
            fail("[%s] nothing stops the sled when it is %s by 1 mm" % (label, name))

    if len(failures) == before:
        ok("[%s] loaded sled slides out over %.0f mm without contact, and is held in X, +Y and Z" % (label, travel))


def seg_dist(q, a, b):
    """Distance from point q to the segment [a, b]."""
    ab = b - a
    l2 = ab.dot(ab)
    if l2 < 1e-12:
        return q.distanceToPoint(a)
    t = max(0.0, min(1.0, (q - a).dot(ab) / l2))
    return q.distanceToPoint(a + ab * t)


def unsupported_reach(solid, face, down):
    """
    For a flat face looking down in print orientation: largest distance between a point
    of the face and the nearest stretch of its outline that has material right under it
    (a support). A strip held on both long sides gives half its width, a bridge gives
    half its span, a cantilever gives its full depth. Returns (reach, enclosed):
    enclosed is True when the whole outline is supported (the top of a closed pocket).
    Returns (None, False) when no part of the outline is supported at all.
    """
    eps = 0.05
    u0, u1, v0, v1 = face.ParameterRange
    n = face.normalAt((u0 + u1) / 2.0, (v0 + v1) / 2.0)
    on_face = lambda q: face.isPartOfDomain(*face.Surface.parameter(q))
    segments, probes = [], []
    enclosed = True
    for e in face.Edges:
        count = max(2, int(e.Length / 2.5))
        a, b = e.FirstParameter, e.LastParameter
        samples = []                        # (point, supported) along this edge
        for i in range(count):
            u = a + (i + 0.5) * (b - a) / count
            p = e.valueAt(u)
            side = e.tangentAt(u).cross(n)
            if side.Length < 1e-9:
                continue
            side.normalize()
            plus, minus = on_face(p + side * eps), on_face(p - side * eps)
            if plus == minus:
                continue                    # cannot tell the inside from the outside here
            if plus:
                side = side * -1.0          # 'side' now points out of the face
            samples.append((p, solid.isInside(p + side * eps + down * eps, 1e-7, True)))
            enclosed = enclosed and samples[-1][1]
            probes.append(p)
            # walk into the face from this edge point to probe its interior
            for depth in (0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 3.0, 4.0, 6.0, 8.0, 12.0, 16.0,
                          24.0, 32.0, 48.0, 64.0, 96.0, 128.0):
                q = p - side * depth
                if not on_face(q):
                    break
                probes.append(q)
        # supported stretches of this edge, extended to the edge ends
        for i, (p, sup) in enumerate(samples):
            if not sup:
                continue
            start = e.valueAt(a) if i == 0 else p
            end = e.valueAt(b) if i == len(samples) - 1 else p
            segments.append((start, p))
            segments.append((p, end))
            if i + 1 < len(samples) and samples[i + 1][1]:
                segments.append((p, samples[i + 1][0]))
    if not segments:
        return None, False
    reach = 0.0
    for q in probes:
        reach = max(reach, min(seg_dist(q, s0, s1) for s0, s1 in segments))
    return reach, enclosed


def check_printability(shapes, label):
    """In print orientation, flat faces looking down (off the bed) must stay close to a support."""
    before = len(failures)
    worst, worst_part = 0.0, ""
    for name, s in shapes.items():
        flipped = name in PRINT_FLIPPED
        bb = s.BoundBox
        if name in PRINT_ON_BACK:
            down = App.Vector(0, 1.0, 0)                      # the back face is on the bed
            on_bed = lambda f: abs(f.CenterOfMass.y - bb.YMax) < 0.05
        else:
            bed = bb.ZMax if flipped else bb.ZMin
            down = App.Vector(0, 0, 1.0 if flipped else -1.0)   # towards the bed, in model axes
            on_bed = lambda f, bed=bed: abs(f.CenterOfMass.z - bed) < 0.05
        for f in s.Faces:
            if f.Surface.__class__.__name__ != "Plane":
                continue
            u0, u1, v0, v1 = f.ParameterRange
            nrm = f.normalAt((u0 + u1) / 2.0, (v0 + v1) / 2.0)
            if nrm.dot(down) < 0.7 or on_bed(f):
                continue
            reach, enclosed = unsupported_reach(s, f, down)
            if reach is None:
                fail("[%s] %s has a flat face hanging in the air in print orientation" % (label, name))
                continue
            if enclosed:
                # top of a closed pocket: a bridge held all around, printers span much more
                if reach > MAX_CAP / 2.0:
                    fail("[%s] %s has a closed pocket %.1f mm wide to bridge in print orientation" % (
                        label, name, 2 * reach))
                continue
            if reach > worst:
                worst, worst_part = reach, name
            if reach > MAX_BRIDGE / 2.0:
                fail("[%s] %s has a flat overhang reaching %.1f mm away from any support in print orientation" % (
                    label, name, reach))
    if len(failures) == before:
        if worst > 0:
            ok("[%s] print orientation: flat overhangs stay within %.1f mm of a support (%s)" % (
                label, worst, worst_part))
        else:
            ok("[%s] print orientation: no flat overhang at all" % label)


def check_sled_switch(sh, shapes, label):
    """Reed switch pocket in the back wall, wire groove up to the deck, magnet under the sled."""
    g = lambda n: float(sh.get(n))
    if not int(round(g("sled_switch"))):
        return
    before = len(failures)
    inside = lambda part, x, y, z: shapes[part].isInside(App.Vector(x, y, z), 1e-6, True)
    x, back = g("sw_x"), g("outer_y")
    z_mid = g("reed_z0") + g("reed_l") / 2
    if inside("Hood", x, back - 0.3, z_mid):
        fail("[%s] no pocket for the reed switch in the back wall" % label)
    if not inside("Hood", x, back - g("reed_depth") - 0.3, z_mid):
        fail("[%s] the reed pocket goes through the back wall" % label)
    if g("wall_t") - g("reed_depth") < 2:
        fail("[%s] less than 2 mm of wall behind the reed switch" % label)
    # closed under the pocket: it must not open in the rebate of the sled floor
    if not inside("Hood", x, back - 0.3, g("reed_z0") - 0.4):
        fail("[%s] the reed pocket opens downwards" % label)
    # the groove of the wires runs to the top of the hood, then over the whole hat
    for part, z in (("Hood", g("body_h") - 0.5), ("Hat", g("frame_z") + 1), ("Hat", g("lens_z") - 0.5)):
        if inside(part, x, back - 0.3, z):
            fail("[%s] the wire groove is interrupted on the %s (z = %.0f)" % (label, part, z))
        if not inside(part, x, back - g("wire_depth") - 0.4, z):
            fail("[%s] the wire groove is deeper than wire_depth on the %s" % (label, part))
    # magnet: blind pocket open under the floor
    my = g("mag_y")
    if inside("Sled", x, my, 0.5):
        fail("[%s] no pocket for the magnet under the sled floor" % label)
    if not inside("Sled", x, my, g("mag_t") + 0.2 + 0.2):
        fail("[%s] the magnet pocket goes through the sled floor" % label)
    if not inside("Sled", x, my + g("mag_d") / 2 + 0.1 + g("mag_edge") / 2, 0.5):
        fail("[%s] the magnet pocket opens in the back edge of the sled" % label)
    # the magnet must end up under the reed pocket, a few millimetres in front of it
    dy = (back - g("reed_depth") + 1.1) - my
    dz = g("reed_z0") - (g("mag_t") / 2)
    if dy > 9 or dz > 6:
        fail("[%s] magnet too far from the reed switch (%.1f mm in front, %.1f mm under)" % (label, dy, dz))
    if len(failures) == before:
        ok("[%s] sled switch: reed pocket closed behind (%.1f mm of wall), groove up to the deck, "
           "magnet %.1f mm in front of the reed and %.1f mm under the bottom of its pocket" % (
               label, g("wall_t") - g("reed_depth"), dy, dz))


def overlap(moving, fixed, move=None):
    """Largest volume shared by one of the moving solids, once moved, and one of the fixed shapes."""
    worst = 0.0
    for m in moving:
        mm = m.copy()
        if move:
            move(mm)
        for f in fixed:
            if mm.BoundBox.intersect(f.BoundBox):
                worst = max(worst, mm.common(f).Volume)
    return worst


def check_board(sh, doc, shapes, label):
    """The camera board (drawn in the model for reference) in its holder and under its clamp."""
    before = len(failures)
    g = lambda n: float(sh.get(n))
    part = lambda n: doc.getObject(n).Shape
    if doc.getObject("RefBoard") is None or doc.getObject("RefCamera") is None:
        fail("[%s] the reference board is missing from the model" % label)
        return
    board, camera = part("RefBoard").Solids, part("RefCamera").Solids
    holder, clamp, deck = shapes["BoardHolder"], shapes["BoardClamp"], shapes["TopDeck"]
    # the lid alone, around the holder: quicker to test than the whole hat
    hat = shapes["Hat"].common(Part.makeBox(
        2 * g("hold_hw") + 30, g("hold_len") + 40, g("lid_t"),
        App.Vector(g("hold_x0") - 15, g("hold_y0") - 15, g("lid_z"))))
    shift = lambda x, y, z: (lambda s: s.translate(App.Vector(x, y, z)))

    # at rest: nothing overlaps, the shield and the USB sockets stand on the holder,
    # the lip of the clamp is on the board, its feet are still above their posts
    for name, moving in (("board", board), ("camera", camera)):
        v = overlap(moving, [holder, clamp, hat])
        if v > 1e-3:
            fail("[%s] the %s overlaps the holder, the clamp or the lid by %.2f mm3" % (label, name, v))
    for n in ("Ref_shield", "Ref_usb0", "Ref_usb1"):
        d = part(n).distToShape(holder)[0]
        if d > 1e-3:
            fail("[%s] %s does not rest on the holder (%.2f mm above it)" % (label, n, d))
    if part("Ref_pcb").distToShape(clamp)[0] > 1e-3:
        fail("[%s] the lip of the clamp does not touch the board" % label)
    gap = clamp.distToShape(holder)[0]
    if not 0.25 <= gap <= 0.8:
        fail("[%s] clamp and holder are %.2f mm apart (0.3 to 0.8 expected: the screws close this gap)" % (label, gap))
    # the camera: its base is in the pocket, it hangs cam_play above its seat, the lens sees through
    seat = part("Ref_cam_base").distToShape(holder)[0]
    if seat > 0.25:
        fail("[%s] the camera pocket is %.2f mm away from the camera base" % (label, seat))
    if overlap(camera, [holder], shift(0, 0, -g("cam_play") + 0.02)) > 1e-3:
        fail("[%s] the camera cannot come down on its seat" % label)
    if overlap(camera, [holder], shift(0, 0, -g("cam_play") - 0.3)) < 1e-3:
        fail("[%s] the camera has no seat under it" % label)
    for x, y, z in ((g("cx"), g("cy"), g("lens_z") + 0.5), (g("cx"), g("cy"), g("lid_z") + 1)):
        if holder.isInside(App.Vector(x, y, z), 1e-6, True) or hat.isInside(App.Vector(x, y, z), 1e-6, True):
            fail("[%s] the lens does not see through the holder and the lid" % label)
    tip = g("pcb_z") - g("comp_h") - g("cam_h") - g("cam_play")
    if tip < g("lid_z"):
        fail("[%s] the lens sticks out %.1f mm under the lid" % (label, g("lid_z") - tip))
    for name, mv in (("to +X", shift(1, 0, 0)), ("to -X", shift(-1, 0, 0)), ("to the front", shift(0, -1, 0))):
        if overlap(camera, [holder], mv) < 1e-3:
            fail("[%s] nothing holds the camera when it moves 1 mm %s" % (label, name))
    # the board cannot move once clamped
    for name, mv, fixed in (("to +X", shift(1, 0, 0), [holder]), ("to -X", shift(-1, 0, 0), [holder]),
                            ("to the back", shift(0, 1, 0), [holder]), ("to the front", shift(0, -1, 0), [holder]),
                            ("up at the antenna", shift(0, 0, 1), [holder]), ("up at the USB end", shift(0, 0, 1), [clamp])):
        if overlap(board, fixed, mv) < 1e-3:
            fail("[%s] nothing stops the board when it moves 1 mm %s" % (label, name))
    # a USB plug in each socket: 13 x 7.5 mm body, 22 mm long, under the clamp and through the deck
    for sx in (-1, 1):
        plug = Part.makeBox(g("plug_w"), 22, 7.5, App.Vector(
            g("bd_xc") + sx * g("usb_pitch") / 2 - g("plug_w") / 2, g("bd_y1") + g("usb_out"),
            g("pcb_z") - g("comp_h") / 2 - 3.75))
        v = overlap([plug], [holder, clamp, hat, deck])
        if v > 1e-3:
            fail("[%s] a USB plug does not reach the %s socket (%.1f mm3 in the way)" % (
                label, "left" if sx < 0 else "right", v))
    # putting the board in, clamp off, memory card in its slot: held at 30 degrees, USB end up,
    # it slides along its own length until the antenna is under the hooks, then it is folded
    # down about its antenna end. A little play towards the back is allowed (the hand is not
    # a hinge). Board and camera move as one, the camera against the shield, then on its seat.
    pivot = App.Vector(g("bd_xc"), g("bd_y0"), g("pcb_z"))
    fixed = holder.fuse(hat)
    used = 0.0
    for case, drop in (("against the shield", 0.0), ("on its seat", g("cam_play"))):
        cam = [c.copy() for c in camera]
        for c in cam:
            c.translate(App.Vector(0, 0, -drop))
        moving = Part.makeCompound(board + cam)

        def hit(angle, slide=0.0, play=0.0):
            m = moving.copy()
            m.rotate(pivot, App.Vector(1, 0, 0), angle)
            a = math.radians(angle)
            m.translate(App.Vector(0, play + slide * math.cos(a), slide * math.sin(a)))
            return m.common(fixed).Volume > 1e-3

        blocked = None
        for slide in (14, 10, 7, 5, 3, 2, 1):
            if hit(30, slide):
                blocked = "it cannot slide under the hooks (stopped %d mm before the end)" % slide
                break
        for angle in (30, 26, 22, 18, 15, 12, 10, 8, 6, 4, 2, 1, 0):
            if blocked:
                break
            free = [play for play in (0.0, 0.3, 0.6) if not hit(angle, 0.0, play)]
            if not free:
                blocked = "it is stopped %d degrees before it lies flat" % angle
            else:
                used = max(used, free[0])
        if blocked:
            fail("[%s] the board cannot be put in its holder with the camera %s: %s" % (label, case, blocked))
    if len(failures) == before:
        ok("[%s] board holder: shield and USB sockets seated, camera %.1f mm above its seat and held on three "
           "sides, board held in every direction under the clamp, a plug reaches each socket, the board slides "
           "under the hooks and folds down from 30 degrees (%.1f mm of play used)" % (label, g("cam_play"), used))


def check_panel(sh, doc, shapes, label):
    """The rotary encoder and the screen board under the panel touch nothing inside the deck."""
    ref = doc.getObject("RefPanel")
    if ref is None:
        return
    before = len(failures)
    others = [s for n, s in shapes.items() if n != "TopPanel"]
    for o in ref.Links:
        v = overlap(o.Shape.Solids, others)
        if v > 1e-3:
            fail("[%s] %s, under the panel, overlaps a part by %.2f mm3" % (label, o.Name, v))
        for n in ("RefRelay", "RefBoost", "RefPcb"):
            r = doc.getObject(n)
            if r is not None and overlap(o.Shape.Solids, r.Shape.Solids) > 1e-3:
                fail("[%s] %s, under the panel, hits %s" % (label, o.Name, n))
    if len(failures) == before:
        ok("[%s] panel: rotary encoder and screen board clear of everything inside the deck" % label)


def check_power(sh, doc, shapes, label):
    """Power modules on the lid: the modules (drawn for reference) sit on their parts and
    touch nothing else, the socket flange is in its notch, the LED wires have their hole."""
    if not any(n in shapes for n in ("UsbMount", "BoostTray", "PcbSocle")):
        return
    before = len(failures)
    g = lambda n: float(sh.get(n))
    others = [s for n, s in shapes.items()]
    homes = [("RefUsbC", "UsbMount")] if "UsbMount" in shapes else []
    homes += [("RefPcb", "PcbSocle")] if "PcbSocle" in shapes else [("RefBoost", "BoostTray"), ("RefRelay", "RelayMount")]
    for ref, home in homes:
        obj = doc.getObject(ref)
        if obj is None:
            fail("[%s] %s is missing from the model" % (label, ref))
            continue
        v = overlap(obj.Shape.Solids, others)
        if v > 1e-3:
            fail("[%s] %s overlaps a printed part by %.2f mm3" % (label, ref, v))
        if obj.Shape.distToShape(shapes[home])[0] > 0.6:
            fail("[%s] %s does not sit on %s" % (label, ref, home))
    relay = doc.getObject("RefRelay") if "RelayMount" in shapes else None
    pcb = doc.getObject("RefPcb") if "PcbSocle" in shapes else None
    if pcb is not None:
        # the board rests on the posts and its headers on the pin strips of the camera board
        posts = shapes["PcbSocle"]
        if overlap(pcb.Shape.Solids, [posts], lambda s: s.translate(App.Vector(0, 0, -0.3))) < 1e-3:
            fail("[%s] the main board does not rest on the posts of its socle" % label)
        strips = [s for o in ("Ref_strip0", "Ref_strip1") for s in doc.getObject(o).Shape.Solids]
        if overlap(pcb.Shape.Solids, strips, lambda s: s.translate(App.Vector(0, 0, -0.3))) < 1e-3:
            fail("[%s] the headers of the main board do not sit on the pin strips of the camera board" % label)
        # room between everything on the board and the deck, the panel; the knob in its hole
        for n, room in (("TopDeck", 0.4), ("TopPanel", 0.4)):
            d = min(o.Shape.distToShape(shapes[n])[0] for o in doc.getObject("RefPcb").Links)
            if d < room:
                fail("[%s] a part of the main board is %.2f mm from %s" % (label, d, n))
        # the charging port: a plug goes in, through the notch of the deck
        bb = doc.getObject("Ref_pcb_charger_usb").Shape.BoundBox
        if bb.YMax < g("outer_y") - 0.8:
            fail("[%s] the USB-C socket of the main board is too far inside the deck" % label)
        plug = Part.makeBox(12.0, 20.0, 6.5, App.Vector(bb.Center.x - 6.0, bb.YMax, bb.Center.z - 3.25))
        hit = [n for n, s_ in shapes.items() if s_.common(plug).Volume > 1e-3]
        if hit:
            fail("[%s] a USB-C plug cannot reach the main board: %s is in the way" % (label, ", ".join(hit)))
        # the lit area of the screen is seen through the window, the LED through its hole
        z = g("deck_z1") + g("ctl_t") / 2
        for dx in (-10.9, 0, 10.9):
            for dy in (-5.5, 0, 5.5):
                if shapes["TopPanel"].isInside(App.Vector(g("pcb_oled_x") + dx, g("pcb_ctl_y") + g("oled096_win_d") + dy, z), 1e-6, True):
                    fail("[%s] the panel hides a part of the screen of the main board" % label)
        if float(sh.get("deck_sound")) == 1:
            # the buzzer of the board: the sound hole of the deck right above it, open
            x, y = g("pcb_bz_x"), g("pcb_bz_y")
            if shapes["TopDeck"].isInside(App.Vector(x, y, g("deck_top_z") - g("deck_top_t") / 2), 1e-6, True):
                fail("[%s] no sound hole in the deck above the buzzer of the main board" % label)
            gap = g("deck_top_z") - g("deck_top_t") - (g("pcbb_z") + g("pcb_t") + 8.5)
            if gap > 3:
                fail("[%s] the buzzer of the main board is more than 3 mm under the deck" % label)
    if relay is not None:
        # the pegs are in the holes of the board, the board rests on the posts and cannot slide
        for mv in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0)):
            if overlap(relay.Shape.Solids, [shapes["RelayMount"]],
                       lambda s, mv=mv: s.translate(App.Vector(*mv))) < 1e-3:
                fail("[%s] nothing holds the relay board when it moves 1 mm along %s" % (label, mv))
        if overlap(relay.Shape.Solids, [shapes["RelayMount"]], lambda s: s.translate(App.Vector(0, 0, -0.3))) < 1e-3:
            fail("[%s] the relay board does not rest on its posts" % label)
    usb = doc.getObject("RefUsbC") if "UsbMount" in shapes else None
    if usb is None and pcb is None and "TopDeck" in shapes:
        # the charger board's own socket is the port: a USB-C socket (9 x 3.3 mm, sticking
        # out 0.8 mm past the board) at the back end of the charger board, in its notch
        x, z = g("chg_x"), g("lens_z") + 1.6
        sock = Part.makeBox(9.0, 7.5, 3.3, App.Vector(x - 4.5, g("chg_y0") + g("board_clr") + g("chg_board_l") - 6.7, z))
        if sock.BoundBox.YMax < g("outer_y"):
            fail("[%s] the USB-C socket of the charger board does not reach the back face" % label)
        hit = [n for n, s_ in shapes.items() if s_.common(sock).Volume > 1e-3]
        if hit:
            fail("[%s] the USB-C socket of the charger board hits %s" % (label, ", ".join(hit)))
        plug = Part.makeBox(12.0, 20.0, 6.5, App.Vector(x - 6.0, sock.BoundBox.YMax, z - 1.6))
        hit = [n for n, s_ in shapes.items() if s_.common(plug).Volume > 1e-3]
        if hit:
            fail("[%s] a USB-C plug cannot reach the charger board: %s is in the way" % (label, ", ".join(hit)))
    if usb is not None:
        if overlap(usb.Shape.Solids, [shapes["UsbMount"]], lambda s: s.translate(App.Vector(0, -1.5, 0))) < 1e-3:
            fail("[%s] nothing stops the USB-C socket when it is pushed in" % label)
        if overlap(usb.Shape.Solids, [shapes["TopDeck"]], lambda s: s.translate(App.Vector(0, 0, 0))) > 1e-3:
            fail("[%s] the flange of the USB-C socket hits the deck" % label)
    # LED wires: a hole through the lid, from the LED plenum into the deck
    if float(sh.get("led_cable")) == 1:
        x, y = g("led_hx"), g("led_hy")
        for z in (g("lid_z") + 0.5, g("lens_z") - 0.5):
            if shapes["Hat"].isInside(App.Vector(x, y, z), 1e-6, True):
                fail("[%s] no hole in the lid for the LED wires" % label)
                break
        for z in (g("lid_z") - 2, g("lens_z") + 2):
            p = App.Vector(x, y, z)
            if any(s.isInside(p, 1e-6, True) for s in others):
                fail("[%s] the hole of the LED wires is covered at z = %.1f" % (label, z))
    if len(failures) == before and pcb is not None:
        ok("[%s] main board: on its six posts and on the pin strips, touching nothing else, a plug reaches its charging "
           "port, screen and knob in the openings of the panel, sound hole above its buzzer, LED wires through the lid" % label)
    elif len(failures) == before:
        ok("[%s] power modules: USB-C port (%s) reachable, step-up board "
           "and relay board in place and touching nothing else, relay held by its pegs, LED wires through the lid"
           % (label, "panel socket in its mount" if usb is not None else "socket of the charger board"))


def set_param(sh, name, value):
    for i in range(1, 200):
        if sh.getAlias("B%d" % i) == name:
            sh.set("B%d" % i, repr(float(value)))
            return
    raise KeyError(name)


def main():
    here = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else os.getcwd()
    path = os.environ.get("CHAMBER_FCSTD", os.path.join(here, "reef_colorimeter_chamber.FCStd"))
    doc = App.openDocument(path)
    sh = doc.getObject("Params")
    g = lambda n: float(sh.get(n))
    base = check_geometry(doc, "default")

    # expected derived values for the default parameters
    z_ref, lens_z, lens_height = g("z_ref"), g("lens_z"), g("lens_height")
    cx, cy = g("cx"), g("cy")
    if abs((lens_z - z_ref) - lens_height) > 1e-6:
        fail("lens plane is not lens_height above the plate top")
    else:
        ok("lens plane is %.1f mm above the plate top surface" % lens_height)
    if abs(base["BoardHolder"].BoundBox.ZMin - lens_z) > 1e-6:
        fail("the board holder does not stand on the lid")
    # locating pins: blind holes in the lid, in line with the holes of the holder
    for n in ("pin_ya", "pin_yb"):
        x, y = g("bd_xc"), g(n)
        if base["Hat"].isInside(App.Vector(x, y, lens_z - 0.5), 1e-6, True) or \
                base["BoardHolder"].isInside(App.Vector(x, y, lens_z + 0.5), 1e-6, True):
            fail("no hole for the locating pin at Y = %.1f" % y)
        if not base["Hat"].isInside(App.Vector(x, y, lens_z - g("pin_depth") - 0.4), 1e-6, True):
            fail("the hole of the locating pin at Y = %.1f goes through the lid" % y)
    if abs(base["Hat"].BoundBox.ZMax - lens_z) > 1e-6:
        fail("hat top is not at lens_z")
    if base["Hat"].isInside(App.Vector(cx, cy, g("lid_z") + 1), 1e-6, True):
        fail("lens hole is not open on the camera axis")
    # hood and sled both stand on the table
    for n in ("Hood", "Sled"):
        if abs(base[n].BoundBox.ZMin) > 1e-6:
            fail("%s does not stand on the table (Z = 0)" % n)
    # the hood has no floor: nothing under the camera axis below the diffuser
    if base["Hood"].isInside(App.Vector(cx, cy, 1.0), 1e-6, True):
        fail("the hood still has a floor")
    # the door flange is flush with the front face and covers the doorway
    if abs(base["Sled"].BoundBox.YMin + g("tab_len")) > 1e-6:
        fail("pull tab length is not tab_len")
    if base["Sled"].BoundBox.ZMax <= g("door_z"):
        fail("door flange does not rise above the doorway")
    # plates: centred on the camera axis, top at z_ref, something recessed under the axis
    for t in sorted(PLATES):
        bb = base[t].BoundBox
        if abs(bb.Center.x - cx) > 1e-6 or abs(bb.Center.y - cy) > 1e-6:
            fail("%s is not centred on the camera axis" % t)
        if abs(bb.ZMax - z_ref) > 1e-6:
            fail("%s top is not at z_ref" % t)
        if base[t].isInside(App.Vector(cx, cy, z_ref - 0.3), 1e-6, True):
            fail("%s: nothing is recessed under the camera axis" % t)
    # second vial type: a narrower step, same centre, vial2_step deeper
    pv = base["PlateVial"]
    step_z = z_ref - g("vial_depth") - g("vial2_step") / 2
    ring_r = (g("vial_pr") + g("vial2_pr")) / 2
    if pv.isInside(App.Vector(cx, cy, step_z), 1e-6, True):
        fail("PlateVial: the second vial recess is missing")
    elif not pv.isInside(App.Vector(cx + ring_r, cy, step_z), 1e-6, True):
        fail("PlateVial: no step between the two vial recesses")
    else:
        ok("vial plate: recess %.1f mm, then %.1f mm %.1f mm deeper (second vial)" % (
            2 * g("vial_pr"), 2 * g("vial2_pr"), g("vial2_step")))
    # the vial plate has a grey witness pocket on each side of the vial recess
    wit_dy = g("wit_dy")
    for sign in (1, -1):
        if base["PlateVial"].isInside(App.Vector(cx, cy + sign * wit_dy, z_ref - 0.3), 1e-6, True):
            fail("PlateVial: witness pocket missing on the %s side" % ("+Y" if sign > 0 else "-Y"))
    # light traps: overlaps of the moving joints
    side_lap = g("wall_t") - g("panel_sh") - g("clr")
    floor_lap = g("floor_lap") - g("clr")
    if min(side_lap, floor_lap, g("panel_m")) < 1.5:
        fail("a sled joint overlaps by less than 1.5 mm")
    else:
        ok("sled joints overlap: door sides %.2f mm, door top %.1f mm, floor edges %.2f mm" % (
            side_lap, g("panel_m"), floor_lap))
    check_sled_motion(sh, base, "default")
    check_printability(base, "default")
    check_sled_switch(sh, base, "default")
    check_board(sh, doc, base, "default")
    check_power(sh, doc, base, "default")
    check_panel(sh, doc, base, "default")

    # ---- parametric variants -------------------------------------------
    variants = [
        ("big vial + taller", {"vial_d": 36, "vial_top_d": 38, "vial_h": 85, "lens_height": 190}),
        ("other cards", {"rs_w": 120, "rs_h": 80, "co_w": 90, "co_h": 95}),
        # a narrower battery too: the charger pocket has to stay clear of this longer board
        ("other board", {"board_l": 55, "board_w": 26, "lens_a": 13, "lens_b": 13, "board_t": 1.2, "comp_h": 3.4,
                         "ant_w": 16, "ant_l": 6, "cam_sq": 8.6, "cam_sq_h": 3, "cam_h": 6.6, "cam_barrel_d": 7.9,
                         "usb_pitch": 10.6, "lens_hole_d": 13, "aperture_d": 40, "batt_w": 32}),
        ("bigger witness", {"wit_w": 30, "wit_h": 25, "wit_gap": 10}),
        ("thicker shell", {"wall_t": 8, "floor_t": 4, "floor_lap": 4, "panel_t": 4, "panel_sh": 2.5, "door_clr": 15}),
        ("other deck", {"deck_h": 42, "deck_wall": 3, "deck_skirt": 8, "ctl_w": 132, "ctl_d": 54, "ctl_t": 3,
                        "oled096_pcb_w": 29, "oled096_pcb_h": 29, "btn_pitch": 21, "batt_l": 62, "batt_w": 32,
                        "buzzer_d": 14, "sound_x": 26}),
        ("other switch", {"sw_off": -30, "reed_l": 15, "reed_w": 2.4, "reed_depth": 3.2, "mag_d": 8, "mag_edge": 1.5,
                          "chg_board_l": 26, "chg_board_w": 17}),
    ]
    if os.environ.get("CHAMBER_VARIANTS", "1") == "0":
        variants = []
    if g("deck_power") == 2:
        # the main board is a real object, drawn for the default chamber: other outer sizes,
        # camera boards or deck heights are out of its reach
        variants = [v for v in variants if v[0] == "other switch"]
    keys = sorted({k for _, ov in variants for k in ov} | {"lens_height"})
    default_vals = {k: g(k) for k in keys}
    for label, ov in variants:
        for k, v in default_vals.items():
            set_param(sh, k, v)
        for k, v in ov.items():
            set_param(sh, k, v)
        refresh(doc)
        before = len(failures)
        shapes = check_geometry(doc, label)
        # dimensions must really follow the parameters
        outer_x = g("outer_x")
        if abs(shapes["Hood"].BoundBox.XLength - outer_x) > 1e-6:
            fail("[%s] hood width does not follow outer_x" % label)
        if abs((g("lens_z") - g("z_ref")) - ov.get("lens_height", default_vals["lens_height"])) > 1e-6:
            fail("[%s] lens height not respected" % label)
        check_sled_motion(sh, shapes, label)
        check_printability(shapes, label)
        check_sled_switch(sh, shapes, label)
        check_board(sh, doc, shapes, label)
        check_power(sh, doc, shapes, label)
        check_panel(sh, doc, shapes, label)
        if len(failures) == before:
            ok("[%s] parametric rebuild consistent (outer %.1f x %.1f, hood %.1f mm, door %.1f mm)" % (
                label, outer_x, g("outer_y"), g("body_h"), g("door_z")))

    print("\nRESULT:", "PASS" if not failures else "FAIL (%d)" % len(failures))
    sys.stdout.flush()
    if failures:
        os._exit(1)


main()
