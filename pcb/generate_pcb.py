#!/usr/bin/env python3
"""
Power board of the reef colorimeter: a carrier that plugs on the pins of the
Freenove ESP32-S3-WROOM CAM board, in the top deck, and takes the place of the
separate modules (charger, step-up, relay).

Through-hole parts only. On the board: the charger module (TP4056 USB-C) and
the step-up module (MT3608) lying in outlines of the silkscreen, a power path
of two Schottky diodes (the USB input feeds the board while the cell charges),
the switch of the LED strip (IRLZ44N) and the driver of the buzzer (PN2222A),
the divider for the battery level, and connectors for the USB-C panel socket,
the LED strip, the buzzer and the control panel (screen, buttons, state LED).

Writes, next to this script:
    reef_colorimeter_power.kicad_pro / .kicad_sch / .kicad_pcb
                                  KiCad 7 project (EasyEDA Pro imports it)
    fabrication/                  bill of materials (Gerber and drill files once routed)
    img/                          pictures of the schematic and of the board

Needs KiCad 7 (its Python module pcbnew and kicad-cli) and the Python package
kiutils. The board is written unrouted (the connections show as ratsnest
lines, to route in KiCad or EasyEDA). With FREEROUTING=/path/to/freerouting.jar
(and Java) the script also tries to route it with Freerouting 1.9 (not tried).

Coordinates: millimetres in the frame of the lid of the chamber (X to the
right, Y towards the back, as in cad/generate_chamber.py). The board sits
above the camera board, its four holes on the posts of the part 17_pcb_socle.
Keep PCB_* below and the pcb_* parameters of the CAD model in step.
"""
import json
import math
import os
import shutil
import subprocess
import sys
import uuid

import pcbnew
from kiutils.items.common import Effects, Font, Position, Property
from kiutils.items.schitems import GlobalLabel, NoConnect, SchematicSymbol, Text
from kiutils.schematic import Schematic
from kiutils.symbol import SymbolLib

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "reef_colorimeter_power"
KICAD_SYM = "/usr/share/kicad/symbols"
KICAD_FP = "/usr/share/kicad/footprints"

# ---------------------------------------------------------------------------
# Where things are, in the frame of the lid (same numbers as the CAD model)
# ---------------------------------------------------------------------------
PCB_X0, PCB_Y0, PCB_W, PCB_L = 30.0, 48.0, 88.0, 66.0     # outline of the board (over the battery on the left)
# centre of the buzzer: keep it in step with pcb_bz_x / pcb_bz_y of the CAD model
BUZZER_XY = (109.5, 100.3)
PCB_HOLES = [(51.8, 53.0), (102.0, 53.0), (51.8, 107.0), (102.0, 107.0)]
# Pins of the Freenove board (camera down, USB at the back): two rows of 20,
# 25.4 mm apart, the first pin 1.32 mm from the antenna end of the board
ESP_XC, ESP_Y0 = 76.3, 49.85
ROW_DX, PIN0, PITCH = 12.7, 1.32, 2.54
# Row on the -X side, from the antenna end; row on the +X side, from the antenna end
# (Freenove ESP32-S3-WROOM CAM, FNK0085: check them on the silkscreen of yours)
ROW_MINUS = ["3V3", "RST", "IO4", "IO5", "IO6", "IO7", "IO15", "IO16", "IO17", "IO18", "IO8", "IO3", "IO46", "IO9",
             "IO10", "IO11", "IO12", "IO13", "IO14", "5V"]
ROW_PLUS = ["GND", "TX", "RX", "IO1", "IO2", "IO42", "IO41", "IO40", "IO39", "IO38", "IO37", "IO36", "IO35", "IO0",
            "IO45", "IO48", "IO47", "IO21", "IO20", "IO19"]
# board pin -> net of the power board (the others are left free)
ESP_NETS = {"3V3": "+3V3", "GND": "GND", "5V": "ESP_5V", "IO14": "LIGHT", "IO3": "BUZZ", "IO2": "VBAT_SENSE",
            "IO1": "BTN_A", "IO41": "BTN_B", "IO42": "BTN_C", "IO21": "SDA", "IO47": "SCL", "IO48": "RGB_LED"}

POWER_NETS = ["VBUS", "VBAT", "VSYS", "+5V", "ESP_5V", "LED_K", "BUZ_K", "GND"]


def esp_pin(side, k):
    x = ESP_XC + (ROW_DX if side > 0 else -ROW_DX)
    return x, ESP_Y0 + PIN0 + PITCH * k


# ---------------------------------------------------------------------------
# Parts, all through-hole: reference, value, symbol, footprint, pins {number: net},
# place (x, y in the lid frame, rotation in degrees, "F" or "B"), LCSC (empty: hand-soldered)
# The charger and the step-up are the usual modules (TP4056 USB-C, MT3608): no
# through-hole chip does their job. They lie on the board in an outline of the
# silkscreen, held by double-sided foam tape, and a short wire joins each of their
# pads to the pair of holes beside them. Their exact size and pads differ from one
# maker to the next: this way any of them fits.
# ---------------------------------------------------------------------------
RES = "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal"
CDISC = "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm"
DO41 = "Diode_THT:D_DO-41_SOD81_P10.16mm_Horizontal"
DO35 = "Diode_THT:D_DO-35_SOD27_P7.62mm_Horizontal"
PADS2 = "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical"
JST2 = "Connector_JST:JST_PH_S2B-PH-K_1x02_P2.00mm_Horizontal"

# outlines of the two modules on the silkscreen: name, x0, y0, x1, y1 (lid frame)
MODULES = [("TP4056 USB-C (charger)", 31.0, 70.0, 48.5, 99.0), ("MT3608 (5 V)", 67.0, 59.0, 84.0, 95.5)]

PARTS = [
    # USB input (wires of the USB-C panel socket)
    ("J1", "USB_IN", "Connector_Generic:Conn_01x02", JST2, {"1": "VBUS", "2": "GND"}, (36.0, 111.5, 180, "F"), ""),
    # charger module: its IN+ / IN- pads to P1, its OUT+ / OUT- pads to P2; the battery is
    # soldered on its B+ / B- pads
    ("P1", "TP4056_IN", "Connector_Generic:Conn_01x02", PADS2, {"1": "VBUS", "2": "GND"}, (37.0, 102.5, 90, "F"), ""),
    ("P2", "TP4056_OUT", "Connector_Generic:Conn_01x02", PADS2, {"1": "VBAT", "2": "GND"}, (37.0, 66.5, 90, "F"), ""),
    # power path, two Schottky diodes: the USB input feeds the board when present (the cell
    # then charges without load), the cell otherwise
    ("D3", "1N5819", "Diode:1N5819", DO41, {"1": "VSYS", "2": "VBUS"}, (33.0, 62.5, 0, "F"), ""),
    ("D7", "1N5819", "Diode:1N5819", DO41, {"1": "VSYS", "2": "VBAT"}, (33.0, 58.5, 0, "F"), ""),
    ("C3", "10u", "Device:C", CDISC, {"1": "VSYS", "2": "GND"}, (44.5, 66.5, 0, "F"), ""),
    # step-up module: VIN+ / VIN- to P3, VOUT+ / VOUT- to P4 (set it to 5.1 V before)
    ("P3", "MT3608_IN", "Connector_Generic:Conn_01x02", PADS2, {"1": "VSYS", "2": "GND"}, (74.0, 56.0, 90, "F"), ""),
    ("P4", "MT3608_OUT", "Connector_Generic:Conn_01x02", PADS2, {"1": "+5V", "2": "GND"}, (74.0, 98.0, 90, "F"), ""),
    ("C4", "10u", "Device:C", CDISC, {"1": "+5V", "2": "GND"}, (79.5, 103.0, 0, "F"), ""),
    # 5 V of the camera board through D5: a USB cable on the camera board cannot feed the step-up
    ("D5", "1N5819", "Diode:1N5819", DO41, {"1": "ESP_5V", "2": "+5V"}, (56.0, 111.0, 0, "F"), ""),
    # light: IRLZ44N on the minus of the LED strip, lying flat
    ("J3", "LED_STRIP", "Connector_Generic:Conn_01x02", JST2, {"1": "+5V", "2": "LED_K"}, (95.0, 111.5, 180, "F"), ""),
    ("Q2", "IRLZ44N", "Transistor_FET:IRLZ44N", "Package_TO_SOT_THT:TO-220-3_Horizontal_TabDown",
     {"1": "LIGHT_G", "2": "LED_K", "3": "GND"}, (110.0, 85.5, 90, "F"), ""),
    ("R7", "100", "Device:R", RES, {"1": "LIGHT", "2": "LIGHT_G"}, (90.5, 101.5, 0, "F"), ""),
    ("R8", "100k", "Device:R", RES, {"1": "LIGHT_G", "2": "GND"}, (80.0, 107.0, 0, "F"), ""),
    # buzzer on the board: passive magnetic buzzer (12 x 8.5 mm, 16 ohm, pins 7.6 mm apart) on
    # 5 V, PN2222A, diode across it. Its centre is BUZZER_XY (the footprint origin is pad 1,
    # 3.8 mm to the left of it): the sound hole of the top deck is above it
    ("BZ1", "BUZZER_12085", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6",
     {"1": "+5V", "2": "BUZ_K"}, (BUZZER_XY[0] - 3.8, BUZZER_XY[1], 0, "F"), ""),
    ("Q3", "PN2222A", "Transistor_BJT:PN2222A", "Package_TO_SOT_THT:TO-92_Inline",
     {"1": "GND", "2": "BUZZ_B", "3": "BUZ_K"}, (95.0, 78.0, 0, "F"), ""),
    ("R9", "1k", "Device:R", RES, {"1": "BUZZ", "2": "BUZZ_B"}, (92.0, 74.0, 0, "F"), ""),
    ("R10", "10k", "Device:R", RES, {"1": "BUZZ_B", "2": "GND"}, (92.0, 70.5, 0, "F"), ""),
    ("D6", "1N4148", "Diode:1N4148", DO35, {"1": "+5V", "2": "BUZ_K"}, (104.0, 70.0, 90, "F"), ""),
    # level of the cell: 2 x 100 k, on GPIO2
    ("R11", "100k", "Device:R", RES, {"1": "VBAT", "2": "VBAT_SENSE"}, (92.0, 64.0, 0, "F"), ""),
    ("R12", "100k", "Device:R", RES, {"1": "VBAT_SENSE", "2": "GND"}, (92.0, 60.5, 0, "F"), ""),
    ("C6", "100n", "Device:C", CDISC, {"1": "VBAT_SENSE", "2": "GND"}, (92.0, 57.0, 0, "F"), ""),
    # control panel: screen (I2C), three buttons, state LED, power
    ("J5", "PANEL", "Connector_Generic:Conn_01x09", "Connector_PinHeader_2.54mm:PinHeader_1x09_P2.54mm_Horizontal",
     {"1": "+5V", "2": "+3V3", "3": "GND", "4": "SDA", "5": "SCL", "6": "BTN_A", "7": "BTN_B", "8": "BTN_C", "9": "RGB_LED"},
     (113.0, 80.0, 0, "F"), ""),
]
# the two rows of the camera board: sockets under the board
SOCKET = "Connector_PinSocket_2.54mm:PinSocket_1x20_P2.54mm_Vertical"
for ref, side, names in (("J6", -1, ROW_MINUS), ("J7", 1, ROW_PLUS)):
    x, y = esp_pin(side, 0)
    pins = {str(k + 1): ESP_NETS.get(n, "") for k, n in enumerate(names)}
    PARTS.append((ref, "ESP_ROW_" + ("MINUS" if side < 0 else "PLUS"), "Connector_Generic:Conn_01x20", SOCKET, pins,
                  (x, y, 0, "B"), ""))
for k, (x, y) in enumerate(PCB_HOLES):
    PARTS.append(("H%d" % (k + 1), "M3", "Mechanical:MountingHole", "MountingHole:MountingHole_3.2mm_M3", {},
                  (x, y, 0, "F"), ""))


# ---------------------------------------------------------------------------
# Schematic
# ---------------------------------------------------------------------------
LIBS = {}


def lib_symbol(lib_id):
    """The symbol of a library, flattened (a derived symbol takes the drawing of its parent)."""
    nick, name = lib_id.split(":")
    path = os.path.join(KICAD_SYM, nick + ".kicad_sym")
    if path not in LIBS:
        LIBS[path] = SymbolLib.from_file(path)
    syms = {s.entryName: s for s in LIBS[path].symbols}
    sym = syms[name]
    import copy
    if sym.extends:
        base = copy.deepcopy(syms[sym.extends])
        own = {p.key: p for p in sym.properties}
        for p in base.properties:
            if p.key in own:
                p.value = own[p.key].value
        base.entryName = name
        for u in base.units:
            u.entryName = name
        sym = base
    else:
        sym = copy.deepcopy(sym)
    sym.extends = None
    sym.libraryNickname = nick
    return sym


def pin_points(sym):
    """{pin number: (x, y, angle)} of the connection point, in symbol coordinates (Y up)."""
    out = {}
    for u in sym.units:
        for p in u.pins:
            out[p.number] = (p.position.X, p.position.Y, p.position.angle or 0)
    return out


def snap(v):
    return round(v / 1.27) * 1.27


def build_schematic(sym_uuids):
    sch = Schematic.create_new()
    sch.version = 20230121
    sch.generator = "reef_colorimeter"
    sch.paper.paperSize = "A3"
    sch.titleBlock = None
    used = {}
    for part in PARTS:
        used[part[2]] = lib_symbol(part[2])
    used["power:PWR_FLAG"] = lib_symbol("power:PWR_FLAG")
    sch.libSymbols = list(used.values())
    root = sch.uuid = str(uuid.uuid4())
    # a grid of parts, grouped like the list above; the connectors of the camera board
    # and of the panel on a row of their own
    col, row = 0, 0
    flags = ["VBUS", "VBAT", "VSYS", "+5V", "GND", "+3V3", "ESP_5V"]
    tall = ("J5", "J6", "J7")
    items = [(p, None) for p in PARTS if p[0] not in tall and not p[0].startswith("H")] + \
        [(None, f) for f in flags] + [(p, None) for p in PARTS if p[0] in tall or p[0].startswith("H")]
    big_col = 0
    for part, flag in items:
        if part:
            ref, value, lib_id, footprint, pins, _, lcsc = part
        else:
            ref, value, lib_id, footprint, pins, lcsc = "#FLG%02d" % flags.index(flag), "PWR_FLAG", "power:PWR_FLAG", "", \
                {"1": flag}, ""
        sym = used[lib_id]
        if ref in tall or ref.startswith("H"):
            x = snap(40 + big_col * 60.96)
            y = snap(30 + (row + 1) * 30.48 + 35)
            big_col += 1
        else:
            x = snap(30 + col * 45.72)
            y = snap(30 + row * 30.48)
        # two-pin passives lie flat: their labels then read left to right
        rot = 90 if lib_id in ("Device:R", "Device:C") else 0
        s = SchematicSymbol()
        s.libraryNickname, s.entryName = lib_id.split(":")
        s.position = Position(x, y, rot)
        s.unit = 1
        s.inBom = not ref.startswith(("H", "#"))
        s.onBoard = not ref.startswith("#")
        s.uuid = sym_uuids.setdefault(ref, str(uuid.uuid4()))
        hide = Effects(font=Font(height=1.27, width=1.27), hide=True)
        show = Effects(font=Font(height=1.27, width=1.27))
        s.properties = [
            Property(key="Reference", value=ref, id=0, position=Position(x, y - 6.35, 0), effects=show if part else hide),
            Property(key="Value", value=value, id=1, position=Position(x, y + 6.35, 0), effects=show if part else hide),
            Property(key="Footprint", value=footprint, id=2, position=Position(x, y, 0), effects=hide),
            Property(key="Datasheet", value="", id=3, position=Position(x, y, 0), effects=hide),
        ]
        if lcsc:
            s.properties.append(Property(key="LCSC", value=lcsc, id=4, position=Position(x, y, 0), effects=hide))
        pts = pin_points(sym)
        s.pins = {num: str(uuid.uuid4()) for num in pts}
        s.instances = []
        from kiutils.items.schitems import SymbolProjectInstance, SymbolProjectPath
        s.instances = [SymbolProjectInstance(name=NAME, paths=[SymbolProjectPath(sheetInstancePath="/" + root,
                                                                                   reference=ref, unit=1)])]
        sch.schematicSymbols.append(s)
        for num, (px, py, ang) in pts.items():
            c, si = round(math.cos(math.radians(rot))), round(math.sin(math.radians(rot)))
            px, py, ang = px * c - py * si, px * si + py * c, (ang + rot) % 360
            ax, ay = x + px, y - py
            net = pins.get(num, "")
            if not net:
                sch.noConnects.append(NoConnect(position=Position(ax, ay), uuid=str(uuid.uuid4())))
                continue
            # the label points away from the body of the symbol
            out = {0: 180, 90: 270, 180: 0, 270: 90}[int(ang) % 360]
            lab = GlobalLabel(text=net, shape="passive", position=Position(ax, ay, out),
                              effects=Effects(font=Font(height=1.0, width=1.0),
                                              justify=__import__("kiutils.items.common", fromlist=["Justify"]).Justify(
                                                  horizontally="right" if out == 180 else "left")),
                              uuid=str(uuid.uuid4()))
            sch.globalLabels.append(lab)
        if not (ref in tall or ref.startswith("H")):
            col += 1
            if col == 8:
                col, row = 0, row + 1
    sch.texts.append(Text(text="Reef colorimeter - power board (generated by pcb/generate_pcb.py)",
                          position=Position(30, 12, 0), effects=Effects(font=Font(height=2.5, width=2.5)),
                          uuid=str(uuid.uuid4())))
    from kiutils.items.schitems import HierarchicalSheetInstance
    sch.sheetInstances = [HierarchicalSheetInstance(instancePath="/", page="1")]
    return sch


# ---------------------------------------------------------------------------
# Board
# ---------------------------------------------------------------------------
def mm(v):
    return pcbnew.FromMM(v)


def kpos(x, y):
    """Lid frame -> KiCad (Y down), the board around (100, 100)."""
    return pcbnew.VECTOR2I(mm(x), mm(200.0 - y))


def lid(v):
    return pcbnew.ToMM(v.x), 200.0 - pcbnew.ToMM(v.y)


def build_board(sym_uuids):
    board = pcbnew.BOARD()
    nets = {}

    def net(name):
        if name not in nets:
            ni = pcbnew.NETINFO_ITEM(board, name)
            board.Add(ni)
            nets[name] = ni
        return nets[name]

    for part in PARTS:
        ref, value, lib_id, footprint, pins, (x, y, rot, side), lcsc = part
        lib, fpname = footprint.split(":")
        fp = pcbnew.FootprintLoad(os.path.join(KICAD_FP, lib + ".pretty"), fpname)
        fp.SetFPIDAsString(footprint)
        fp.SetReference(ref)
        fp.SetValue(value)
        if ref in sym_uuids:
            fp.SetPath(pcbnew.KIID_PATH("/" + sym_uuids[ref]))
        board.Add(fp)
        fp.SetPosition(kpos(x, y))
        fp.SetOrientationDegrees(rot)
        if side == "B":
            fp.Flip(fp.GetPosition(), False)
        if lcsc:
            fp.SetField("LCSC", lcsc) if hasattr(fp, "SetField") else None
        if ref in ("J6", "J7"):
            # every pad takes the net of the pin of the camera board right above it
            row = ROW_MINUS if ref == "J6" else ROW_PLUS
            for pad in fp.Pads():
                px, py = lid(pad.GetPosition())
                k = round((py - ESP_Y0 - PIN0) / PITCH)
                assert 0 <= k < 20 and abs(py - (ESP_Y0 + PIN0 + PITCH * k)) < 0.05, (ref, px, py)
                n = ESP_NETS.get(row[k], "")
                if n:
                    pad.SetNet(net(n))
            continue
        for pad in fp.Pads():
            n = pins.get(pad.GetNumber(), "")
            if n:
                pad.SetNet(net(n))
    # outline with rounded corners
    r = 2.0
    x0, y0, x1, y1 = PCB_X0, PCB_Y0, PCB_X0 + PCB_W, PCB_Y0 + PCB_L

    def seg(a, b):
        s = pcbnew.PCB_SHAPE(board)
        s.SetShape(pcbnew.SHAPE_T_SEGMENT)
        s.SetStart(kpos(*a))
        s.SetEnd(kpos(*b))
        s.SetLayer(pcbnew.Edge_Cuts)
        s.SetWidth(mm(0.1))
        board.Add(s)

    def arc(c, start_deg):
        s = pcbnew.PCB_SHAPE(board)
        s.SetShape(pcbnew.SHAPE_T_ARC)
        s.SetCenter(kpos(*c))
        a = math.radians(start_deg)
        s.SetStart(kpos(c[0] + r * math.cos(a), c[1] + r * math.sin(a)))
        s.SetArcAngleAndEnd(pcbnew.EDA_ANGLE(-90, pcbnew.DEGREES_T), True)
        s.SetLayer(pcbnew.Edge_Cuts)
        s.SetWidth(mm(0.1))
        board.Add(s)

    seg((x0 + r, y0), (x1 - r, y0))
    seg((x1, y0 + r), (x1, y1 - r))
    seg((x1 - r, y1), (x0 + r, y1))
    seg((x0, y1 - r), (x0, y0 + r))
    for c, a in (((x0 + r, y0 + r), 180), ((x1 - r, y0 + r), 270), ((x1 - r, y1 - r), 0), ((x0 + r, y1 - r), 90)):
        arc(c, a)
    # outlines of the modules, with their names
    for name, mx0, my0, mx1, my1 in MODULES:
        for a, b_ in (((mx0, my0), (mx1, my0)), ((mx1, my0), (mx1, my1)), ((mx1, my1), (mx0, my1)), ((mx0, my1), (mx0, my0))):
            sh = pcbnew.PCB_SHAPE(board)
            sh.SetShape(pcbnew.SHAPE_T_SEGMENT)
            sh.SetStart(kpos(*a))
            sh.SetEnd(kpos(*b_))
            sh.SetLayer(pcbnew.F_SilkS)
            sh.SetWidth(mm(0.2))
            board.Add(sh)
        t = pcbnew.PCB_TEXT(board)
        t.SetText(name)
        t.SetPosition(kpos((mx0 + mx1) / 2, (my0 + my1) / 2))
        t.SetTextAngleDegrees(90)
        t.SetLayer(pcbnew.F_SilkS)
        t.SetTextSize(pcbnew.VECTOR2I(mm(1.2), mm(1.2)))
        t.SetTextThickness(mm(0.18))
        board.Add(t)
    # what each pair of module holes takes (the square pad is the first)
    pads = {part[0]: part[5] for part in PARTS}
    for ref, text in (("P1", "IN+ IN-"), ("P2", "OUT+ OUT-"), ("P3", "VIN+ VIN-"), ("P4", "VOUT+ VOUT-")):
        x, y = pads[ref][:2]
        t = pcbnew.PCB_TEXT(board)
        t.SetText(text)
        t.SetPosition(kpos(x + 1.27, y - 2.3))
        t.SetLayer(pcbnew.F_SilkS)
        t.SetTextSize(pcbnew.VECTOR2I(mm(0.9), mm(0.9)))
        t.SetTextThickness(mm(0.14))
        board.Add(t)
    # texts on the silkscreen
    for text, (x, y), size in (("REEF COLORIMETER - POWER", (77.0, 112.3), 0.8),
                               ("ESP32-S3 CAM BELOW: CAMERA DOWN, USB TO THE BACK", (76.5, 49.6), 0.8)):
        t = pcbnew.PCB_TEXT(board)
        t.SetText(text)
        t.SetPosition(kpos(x, y))
        t.SetLayer(pcbnew.F_SilkS)
        t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
        t.SetTextThickness(mm(0.15))
        board.Add(t)
    return board, nets


def add_ground_zones(board, nets):
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        z = pcbnew.ZONE(board)
        z.SetLayer(layer)
        z.SetNet(nets["GND"])
        z.SetLocalClearance(mm(0.3))
        z.SetMinThickness(mm(0.25))
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
        z.SetThermalReliefGap(mm(0.3))
        z.SetThermalReliefSpokeWidth(mm(0.4))
        pts = [(PCB_X0 + 0.5, PCB_Y0 + 0.5), (PCB_X0 + PCB_W - 0.5, PCB_Y0 + 0.5),
               (PCB_X0 + PCB_W - 0.5, PCB_Y0 + PCB_L - 0.5), (PCB_X0 + 0.5, PCB_Y0 + PCB_L - 0.5)]
        outline = z.Outline()
        outline.NewOutline()
        for x, y in pts:
            outline.Append(kpos(x, y))
        board.Add(z)


PROJECT = {
    "board": {"design_settings": {"defaults": {}, "rules": {
        "min_clearance": 0.2, "min_track_width": 0.2, "min_via_diameter": 0.6, "min_via_annular_width": 0.13,
        "min_through_hole_diameter": 0.3, "min_copper_edge_clearance": 0.3, "min_hole_to_hole": 0.25,
        "min_silk_clearance": 0.0}}},
    "meta": {"filename": NAME + ".kicad_pro", "version": 1},
    "net_settings": {
        "classes": [
            {"name": "Default", "clearance": 0.2, "track_width": 0.3, "via_diameter": 0.7, "via_drill": 0.35,
             "diff_pair_gap": 0.25, "diff_pair_width": 0.2, "line_style": 0, "microvia_diameter": 0.3,
             "microvia_drill": 0.1, "pcb_color": "rgba(0, 0, 0, 0.000)", "schematic_color": "rgba(0, 0, 0, 0.000)",
             "wire_width": 6, "bus_width": 12},
            {"name": "Power", "clearance": 0.25, "track_width": 0.8, "via_diameter": 0.9, "via_drill": 0.45,
             "diff_pair_gap": 0.25, "diff_pair_width": 0.2, "line_style": 0, "microvia_diameter": 0.3,
             "microvia_drill": 0.1, "pcb_color": "rgba(0, 0, 0, 0.000)", "schematic_color": "rgba(0, 0, 0, 0.000)",
             "wire_width": 6, "bus_width": 12},
        ],
        "meta": {"version": 3},
        "netclass_assignments": None,
        "netclass_patterns": [{"netclass": "Power", "pattern": n} for n in POWER_NETS if n != "GND"],
    },
    "libraries": {"pinned_footprint_libs": [], "pinned_symbol_libs": []},
    "schematic": {"legacy_lib_dir": "", "legacy_lib_list": []},
    "sheets": [],
    "text_variables": {},
}


def run(cmd, **kw):
    print("$", " ".join(cmd))
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        print(r.stdout[-3000:], r.stderr[-3000:])
    return r


def route(pcb_path):
    jar = os.environ.get("FREEROUTING")
    if not jar or not os.path.isfile(jar):
        print("FREEROUTING not set: the board stays unrouted")
        return False
    board = pcbnew.LoadBoard(pcb_path)
    dsn = pcb_path.replace(".kicad_pcb", ".dsn")
    ses = pcb_path.replace(".kicad_pcb", ".ses")
    if not pcbnew.ExportSpecctraDSN(board, dsn):
        sys.exit("DSN export failed")
    run(["java", "-jar", jar, "-de", dsn, "-do", ses, "-mp", "40", "-dct", "0", "-oit", "0.1"])
    if not os.path.isfile(ses):
        sys.exit("Freerouting wrote no session file")
    if not pcbnew.ImportSpecctraSES(board, ses):
        sys.exit("SES import failed")
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    board.Save(pcb_path)
    for f in (dsn, ses):
        os.remove(f)
    return True


def fabrication(pcb_path, routed):
    """BOM always; Gerber, drill and placement files only for a routed board (an
    unrouted one would be made without its tracks)."""
    fab = os.path.join(HERE, "fabrication")
    if os.path.isdir(fab):
        shutil.rmtree(fab)
    os.makedirs(fab)
    write_bom(fab)
    if not routed:
        return
    gerb = os.path.join(fab, "gerber")
    os.makedirs(gerb)
    run(["kicad-cli", "pcb", "export", "gerbers", "--layers",
         "F.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts", "--subtract-soldermask",
         "--no-protel-ext", "-o", gerb + "/", pcb_path])
    run(["kicad-cli", "pcb", "export", "drill", "--format", "excellon", "--excellon-separate-th",
         "--generate-map", "--map-format", "gerberx2", "-o", gerb + "/", pcb_path])
    shutil.make_archive(os.path.join(fab, NAME + "_gerber"), "zip", gerb)
    shutil.rmtree(gerb)
    # placement in the JLCPCB format (the bottom side holds only the two sockets,
    # soldered by hand like every through-hole part)
    board = pcbnew.LoadBoard(pcb_path)
    with open(os.path.join(fab, NAME + "_cpl.csv"), "w") as f:
        f.write("Designator,Mid X,Mid Y,Layer,Rotation\n")
        for fp in board.GetFootprints():
            ref = fp.GetReference()
            if ref.startswith("H"):
                continue
            x, y = pcbnew.ToMM(fp.GetPosition().x), -pcbnew.ToMM(fp.GetPosition().y)
            layer = "Bottom" if fp.IsFlipped() else "Top"
            f.write("%s,%.3fmm,%.3fmm,%s,%.0f\n" % (ref, x, y, layer, fp.GetOrientationDegrees() % 360))


def write_bom(fab):
    groups = {}
    for ref, value, lib_id, footprint, pins, place, lcsc in PARTS:
        if ref.startswith("H"):
            continue
        key = (value, footprint.split(":")[1], lcsc)
        groups.setdefault(key, []).append(ref)
    with open(os.path.join(fab, NAME + "_bom.csv"), "w") as f:
        f.write("Comment,Designator,Footprint,LCSC,Quantity\n")
        for (value, fpn, lcsc), refs in sorted(groups.items(), key=lambda kv: kv[1][0]):
            f.write('"%s","%s","%s","%s",%d\n' % (value, ",".join(refs), fpn, lcsc, len(refs)))


def pictures(pcb_path, sch_path):
    img = os.path.join(HERE, "img")
    os.makedirs(img, exist_ok=True)
    run(["kicad-cli", "sch", "export", "svg", "-o", img, "--no-background-color", sch_path])
    for name, layers in (("board-top", "F.Cu,F.SilkS,F.Mask,Edge.Cuts"), ("board-bottom", "B.Cu,B.SilkS,Edge.Cuts")):
        run(["kicad-cli", "pcb", "export", "svg", "--layers", layers, "--page-size-mode", "2", "--exclude-drawing-sheet",
             "-o", os.path.join(img, name + ".svg")] + (["--mirror"] if "bottom" in name else []) + [pcb_path])


def main():
    sym_uuids = {}
    sch = build_schematic(sym_uuids)
    sch_path = os.path.join(HERE, NAME + ".kicad_sch")
    sch.to_file(sch_path)
    with open(os.path.join(HERE, NAME + ".kicad_pro"), "w") as f:
        json.dump(PROJECT, f, indent=2)
    for old in ("sym-lib-table", "reef_colorimeter.kicad_sym"):     # from the SMD version
        if os.path.exists(os.path.join(HERE, old)):
            os.remove(os.path.join(HERE, old))
    board, nets = build_board(sym_uuids)
    add_ground_zones(board, nets)
    pcb_path = os.path.join(HERE, NAME + ".kicad_pcb")
    board.Save(pcb_path)
    # zones are filled on a board read back from the file (a board built in memory
    # has no connectivity data yet: filling it crashes pcbnew)
    board = pcbnew.LoadBoard(pcb_path)
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    board.Save(pcb_path)
    routed = route(pcb_path)
    fabrication(pcb_path, routed)
    pictures(pcb_path, sch_path)
    print("routed" if routed else "not routed", "->", pcb_path)


if __name__ == "__main__":
    main()
