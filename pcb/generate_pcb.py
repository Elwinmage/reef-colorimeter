#!/usr/bin/env python3
"""
Main board of the reef colorimeter: one board of 100 x 100 mm that carries
everything. The Freenove ESP32-S3-WROOM CAM board plugs under it, camera down;
on it: the screen (OLED 0.96 in), the knob (EC11), the charger module (TP4056
USB-C), the step-up module (MT3608), the electronic power switch, the switch of
the LED strip, the buzzer, the level of the cell, the state and charge LEDs.

Through-hole parts only, to solder by hand (and, in place of two MOSFETs that are
no longer made, the pads of their surface-mount replacement).

Writes, next to this script:
    reef_colorimeter_power.kicad_pro / .kicad_sch / .kicad_pcb    KiCad 7 project, routed
    fabrication/    Gerber and drill files (zip to order), bill of materials, plan at 1:1
    img/            pictures of the schematic and of the board

Needs KiCad 7 (its Python module pcbnew and kicad-cli) and the Python packages
kiutils, numpy and cairosvg. The tracks are drawn by autoroute.py; no Gerber
file is written when the design rules of KiCad find an error.

Coordinates: millimetres in the frame of the lid of the chamber (X to the
right, Y towards the back, as in cad/generate_chamber.py).
The pcb_* parameters of the CAD model still describe the former 88 x 66 mm board.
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
PCB_X0, PCB_Y0, PCB_W, PCB_L = 24.0, 22.0, 100.0, 100.0     # outline of the board: under the control panel, over the battery
# centre of the buzzer: keep it in step with pcb_bz_x / pcb_bz_y of the CAD model
BUZZER_XY = (109.5, 100.3)
# control panel: centre of the screen board, shaft of the knob, state LED (ctl_cy, enc_x, led_x of the CAD model)
OLED_XY, KNOB_XY, RGB_XY = (37.15, 33.0), (103.25, 33.0), (69.7, 33.0)
OLED_PIN_DY = 11.8                                           # from the centre of the screen board to its row of pins
PCB_HOLES = [(51.8, 53.0), (102.0, 53.0), (51.8, 107.0), (102.0, 107.0), (57.0, 26.5), (119.5, 26.5)]
# Pins of the Freenove board (camera down, USB at the back): two rows of 20,
# 25.4 mm apart, the first pin 1.32 mm from the antenna end of the board
ESP_XC, ESP_Y0 = 76.3, 49.85
ROW_DX, PIN0, PITCH = 12.7, 1.32, 2.54
# Row on the -X side, from the antenna end; row on the +X side, from the antenna end
# (Freenove ESP32-S3-WROOM CAM, FNK0085 v1.1, checked on a board wired by hand: GND is at the USB end)
ROW_MINUS = ["3V3", "RST", "IO4", "IO5", "IO6", "IO7", "IO15", "IO16", "IO17", "IO18", "IO8", "IO3", "IO46", "IO9",
             "IO10", "IO11", "IO12", "IO13", "IO14", "5V"]
ROW_PLUS = ["TX", "RX", "IO1", "IO2", "IO42", "IO41", "IO40", "IO39", "IO38", "IO37", "IO36", "IO35", "IO0",
            "IO45", "IO48", "IO47", "IO21", "IO20", "IO19", "GND"]
# board pin -> net of the power board (the others are left free)
ESP_NETS = {"3V3": "+3V3", "GND": "GND", "5V": "ESP_5V", "IO14": "LIGHT", "IO3": "BUZZ", "IO2": "VBAT_SENSE",
            "IO1": "BTN_A", "IO41": "ENC_A", "IO42": "ENC_B", "IO46": "HOLD", "IO21": "SDA", "IO47": "SCL", "IO48": "RGB_LED"}

POWER_NETS = ["VBUS", "VBAT", "BATT_P", "BATT_N", "VSYS", "VSW", "+5V", "ESP_5V", "LED_K", "BUZ_K", "GND"]


def esp_pin(side, k):
    x = ESP_XC + (ROW_DX if side > 0 else -ROW_DX)
    return x, ESP_Y0 + PIN0 + PITCH * k


# ---------------------------------------------------------------------------
# Parts, all through-hole: reference, value, symbol, footprint, pins {number: net},
# place (x, y in the lid frame, rotation in degrees, "F" or "B"), LCSC (empty: hand-soldered)
# The charger and the step-up are the usual modules (TP4056 USB-C, MT3608 USB-C): no
# through-hole chip does their job.
# ---------------------------------------------------------------------------
RES = "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal"
CDISC = "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm"
DO41 = "Diode_THT:D_DO-41_SOD81_P10.16mm_Horizontal"
DO35 = "Diode_THT:D_DO-35_SOD27_P7.62mm_Horizontal"
PADS2 = "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical"
JST2 = "Connector_JST:JST_PH_S2B-PH-K_1x02_P2.00mm_Horizontal"

# The two modules stand on pins like the screen, but soldered: a female header would be too
# high for the deck. Pins of a 2.54 mm strip cut one by one: their black base is the spacer.
# Holes measured on photos of the modules (28 x 17.5 and 30 x 17.5 mm); the drills are wide
# (1.4 mm for a pin of 0.64 mm) to take up 0.3 mm of error, the holes of the modules the rest.
# name -> centre of the module, size, pads {number: (x, y from the centre)}
CHG_XY, BST_XY = (36.75, 107.4), (76.3, 72.0)
MODULE_FP = {
    # USB-C socket to the back; seen from above: IN- left, IN+ right, then OUT- B- B+ OUT+
    "TP4056_USB_C": (CHG_XY, (17.5, 28.0), {"1": (7.05, 12.35), "2": (-7.05, 12.35), "3": (7.0, -10.8), "4": (3.7, -10.8),
                                         "5": (-3.5, -10.8), "6": (-7.05, -10.8)}),
    # USB-C socket (not used) to the front: VIN+ left, VIN- right; OUT+ left, OUT- right
    "MT3608_USB_C": (BST_XY, (17.5, 30.0), {"1": (-7.2, -13.2), "2": (7.2, -13.2), "3": (-7.2, 13.2), "4": (7.2, 13.2)}),
}
MODULES = [(n, c[0] - w / 2, c[1] - l / 2, c[0] + w / 2, c[1] + l / 2)
           for n, (c, (w, l), _) in (("TP4056 USB-C", MODULE_FP["TP4056_USB_C"]), ("MT3608", MODULE_FP["MT3608_USB_C"]))]
OLED_BOX = (24.8, 19.5, 49.5, 46.5)

PADS4 = "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical"
SOCK4 = "Connector_PinSocket_2.54mm:PinSocket_1x04_P2.54mm_Vertical"
CPOL = "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm"
TO220 = "Package_TO_SOT_THT:TO-220-3_Horizontal_TabDown"
SOT23 = "Package_TO_SOT_SMD:SOT-23_Handsoldering"
TO92 = "Package_TO_SOT_THT:TO-92_Inline_Wide"
C2, C4 = "Connector_Generic:Conn_01x02", "Connector_Generic:Conn_01x04"

PARTS = [
    # --- charge -----------------------------------------------------------
    # charger module, on 6 pins: IN+ IN- OUT+ B+ B- OUT-
    ("U1", "TP4056_USB_C", "Connector_Generic:Conn_01x06", "reef_colorimeter:TP4056_USB_C",
     {"1": "VBUS", "2": "GND", "3": "VBAT", "4": "BATT_P", "5": "BATT_N", "6": "GND"}, (*CHG_XY, 0, "F"), ""),
    # the cell: 1 = plus. Its minus is NOT the ground: the protection of the module is in between
    ("J2", "BATTERY", C2, JST2, {"1": "BATT_P", "2": "BATT_N"}, (30.5, 56.5, 270, "F"), ""),
    # charge LEDs, optional: two wires from the CHRG (7) and STDBY (6) pins of the TP4056
    ("D1", "RED_CHARGING", "Device:LED", "LED_THT:LED_D3.0mm", {"1": "CHRG", "2": "CHRG_A"}, (55.5, 115.0, 0, "F"), ""),
    ("D2", "GREEN_FULL", "Device:LED", "LED_THT:LED_D3.0mm", {"1": "STDBY", "2": "FULL_A"}, (61.5, 115.0, 0, "F"), ""),
    ("R14", "1k", "Device:R", RES, {"1": "VBUS", "2": "CHRG_A"}, (57.0, 110.5, 0, "F"), ""),
    ("R15", "1k", "Device:R", RES, {"1": "VBUS", "2": "FULL_A"}, (57.0, 107.0, 0, "F"), ""),
    ("P5", "CHRG_STDBY", C2, PADS2, {"1": "CHRG", "2": "STDBY"}, (48.3, 101.9, 0, "F"), ""),
    # --- supply: USB when there, else the cell --------------------------------
    # D3 from USB; Q4 (P-MOSFET as an ideal diode) from the cell, closed by USB on its gate
    ("D3", "1N5819", "Diode:1N5819", DO41, {"1": "VSYS", "2": "VBUS"}, (48.5, 95.5, 0, "F"), ""),
    ("Q4", "NDP6020P", "Transistor_FET:IRF9540N", TO220, {"1": "VBUS", "2": "VBAT", "3": "VSYS"}, (46.0, 81.0, 90, "F"), ""),
    ("R13", "10k", "Device:R", RES, {"1": "VBUS", "2": "GND"}, (51.5, 91.5, 0, "F"), ""),
    # --- power switch: the knob switches on, GPIO46 keeps on, the ESP switches off -------
    ("Q1", "NDP6020P", "Transistor_FET:IRF9540N", TO220, {"1": "GATE", "2": "VSW", "3": "VSYS"}, (46.0, 67.5, 90, "F"), ""),
    ("R1", "100k", "Device:R", RES, {"1": "VSYS", "2": "GATE"}, (51.5, 77.5, 0, "F"), ""),
    # soft start (R4, C5): without it the capacitors pull some 10 A from the cell at switch on
    ("R4", "10k", "Device:R", RES, {"1": "GATE", "2": "LATCH"}, (51.5, 70.5, 0, "F"), ""),
    ("C5", "100n", "Device:C", CDISC, {"1": "GATE", "2": "VSW"}, (51.5, 74.0, 0, "F"), ""),
    ("Q2", "PN2222A", "Transistor_BJT:PN2222A", TO92, {"1": "GND", "2": "HOLD_B", "3": "LATCH"}, (92.3, 95.0, 0, "F"), ""),
    ("R2", "10k", "Device:R", RES, {"1": "HOLD", "2": "HOLD_B"}, (51.5, 87.5, 0, "F"), ""),
    ("R3", "100k", "Device:R", RES, {"1": "HOLD_B", "2": "GND"}, (51.5, 84.0, 0, "F"), ""),
    ("D4", "1N4148", "Diode:1N4148", DO35, {"1": "BTN", "2": "LATCH"}, (84.0, 31.0, 0, "F"), ""),
    ("D5", "1N4148", "Diode:1N4148", DO35, {"1": "BTN", "2": "BTN_A"}, (84.0, 27.0, 0, "F"), ""),
    # the NDP6020P is no longer made: on the bottom side, under each of them, the pads of an
    # AO3401A (SOT-23, still made). Solder one or the other, never both
    ("Q6", "AO3401A", "Transistor_FET:AO3401A", SOT23, {"1": "GATE", "2": "VSYS", "3": "VSW"}, (40.5, 70.0, 180, "B"), ""),
    ("Q7", "AO3401A", "Transistor_FET:AO3401A", SOT23, {"1": "VBUS", "2": "VSYS", "3": "VBAT"}, (40.5, 83.5, 180, "B"), ""),
    # a jumper here bridges Q1: always on, the board then works without the power switch
    ("JP1", "ALWAYS_ON", C2, PADS2, {"1": "VSYS", "2": "VSW"}, (57.0, 62.5, 90, "F"), ""),
    # --- 5 V --------------------------------------------------------------
    ("C3", "100u 10V", "Device:C_Polarized", CPOL, {"1": "VSW", "2": "GND"}, (57.5, 47.5, 0, "F"), ""),
    # step-up module, on 4 pins: VIN+ VIN- VOUT+ VOUT-
    ("U2", "MT3608_USB_C", "Connector_Generic:Conn_01x04", "reef_colorimeter:MT3608_USB_C",
     {"1": "VSW", "2": "GND", "3": "+5V", "4": "GND"}, (*BST_XY, 0, "F"), ""),
    ("C4", "220u 10V", "Device:C_Polarized", CPOL, {"1": "+5V", "2": "GND"}, (82.5, 97.0, 0, "F"), ""),
    # 5 V of the camera board through D6: a USB cable on the camera board cannot feed the step-up
    ("D6", "1N5819", "Diode:1N5819", DO41, {"1": "ESP_5V", "2": "+5V"}, (66.5, 97.0, 0, "F"), ""),
    # --- light: IRLZ44N on the minus of the LED strip ---------------------------
    ("J3", "LED_STRIP", C2, JST2, {"1": "+5V", "2": "LED_K"}, (117.5, 113.0, 90, "F"), ""),
    ("Q3", "IRLZ44N", "Transistor_FET:IRLZ44N", TO220, {"1": "LIGHT_G", "2": "LED_K", "3": "GND"}, (114.0, 82.5, 90, "F"), ""),
    ("R7", "100", "Device:R", RES, {"1": "LIGHT", "2": "LIGHT_G"}, (80.0, 103.5, 0, "F"), ""),
    ("R8", "100k", "Device:R", RES, {"1": "LIGHT_G", "2": "GND"}, (80.0, 107.0, 0, "F"), ""),
    # --- buzzer: passive magnetic one (12 x 8.5 mm, 16 ohm, pins 7.6 mm apart) on 5 V. Its centre
    # is BUZZER_XY (the footprint origin is pad 1, 3.8 mm to the left): the sound hole is above it
    ("BZ1", "BUZZER_12085", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6",
     {"1": "+5V", "2": "BUZ_K"}, (BUZZER_XY[0] - 3.8, BUZZER_XY[1], 0, "F"), ""),
    ("Q5", "PN2222A", "Transistor_BJT:PN2222A", TO92, {"1": "GND", "2": "BUZZ_B", "3": "BUZ_K"}, (106.0, 72.0, 0, "F"), ""),
    ("R9", "1k", "Device:R", RES, {"1": "BUZZ", "2": "BUZZ_B"}, (93.0, 74.0, 0, "F"), ""),
    ("R10", "10k", "Device:R", RES, {"1": "BUZZ_B", "2": "GND"}, (93.0, 70.5, 0, "F"), ""),
    ("D7", "1N4148", "Diode:1N4148", DO35, {"1": "+5V", "2": "BUZ_K"}, (118.5, 68.0, 90, "F"), ""),
    # --- level of the cell, after the power switch (nothing drawn when off): a third of the
    # voltage on GPIO2. A third, not a half: the LED of the camera board on GPIO2 would bend it
    ("R11", "200k", "Device:R", RES, {"1": "VSW", "2": "VBAT_SENSE"}, (93.0, 65.5, 0, "F"), ""),
    ("R12", "100k", "Device:R", RES, {"1": "VBAT_SENSE", "2": "GND"}, (93.0, 62.0, 0, "F"), ""),
    ("C6", "100n", "Device:C", CDISC, {"1": "VBAT_SENSE", "2": "GND"}, (106.0, 64.0, 0, "F"), ""),
    # --- control panel, on the board ------------------------------------------
    # screen on a socket: GND VDD SCK SDA, its row of pins towards the back
    ("J5", "OLED_0.96", C4, SOCK4, {"1": "GND", "2": "+3V3", "3": "SCL", "4": "SDA"},
     (OLED_XY[0] - 3.81, OLED_XY[1] + OLED_PIN_DY, 90, "F"), ""),
    # the footprint origin is pad A, 7.5 mm left and 2.5 mm above the shaft
    ("SW1", "EC11", "Device:RotaryEncoder_Switch", "Rotary_Encoder:RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm",
     {"A": "ENC_A", "B": "ENC_B", "C": "GND", "S1": "BTN", "S2": "GND"}, (KNOB_XY[0] - 7.5, KNOB_XY[1] + 2.5, 0, "F"), ""),
    # state LED, optional: PL9823-F5 (1 DIN, 2 VDD, 3 GND, 4 DOUT), the same signal as the LED of
    # the camera board; D8 lowers its supply so that 3.3 V is a high level for it
    ("D9", "PL9823-F5", C4, "LED_THT:LED_D5.0mm-4_RGB_Wide_Pins", {"1": "RGB_LED", "2": "LED_V", "3": "GND", "4": ""},
     (RGB_XY[0] - 3.24, RGB_XY[1], 0, "F"), ""),
    ("D8", "1N4148", "Diode:1N4148", DO35, {"1": "LED_V", "2": "ESP_5V"}, (66.0, 42.0, 0, "F"), ""),
    ("C7", "100n", "Device:C", CDISC, {"1": "LED_V", "2": "GND"}, (67.0, 26.5, 0, "F"), ""),
]
# texts of the silkscreen: text, x, y, size, angle
SILK = [
    ("REEF COLORIMETER", 78.0, 46.6, 1.5), ("v1.2", 92.0, 46.6, 1.0), ("github.com/Elwinmage/reef-colorimeter", 88.0, 23.5, 0.9),
    ("SET TO 5.2 V FIRST", 80.0, 72.0, 0.9, 90), ("TRIMMER SIDE", 69.3, 75.5, 0.8, 90),
    ("IN+", 41.0, 119.75, 0.8), ("IN-", 32.3, 119.75, 0.8), ("USB-C TO THE BACK", 36.75, 116.6, 0.9),
    ("OUT-", 29.9, 99.2, 0.8), ("B-", 33.3, 99.2, 0.8), ("B+", 40.3, 99.2, 0.8), ("OUT+", 43.7, 99.2, 0.8),
    ("CHRG", 51.6, 101.4, 0.8), ("STDBY", 52.0, 99.5, 0.8),
    ("BATTERY", 36.5, 53.0, 0.9), ("+", 33.0, 56.5, 1.3), ("-", 33.0, 54.5, 1.3),
    ("ALWAYS ON", 58.3, 60.2, 0.8),
    ("VIN+", 72.2, 58.8, 0.8), ("VIN-", 80.4, 58.8, 0.8), ("OUT+", 72.2, 85.2, 0.8), ("OUT-", 80.4, 85.2, 0.8),
    ("USB-C TO THE FRONT", 76.3, 61.6, 0.8),
    ("LED STRIP", 117.5, 108.0, 0.8), ("+", 115.0, 113.0, 1.3), ("-", 115.0, 115.0, 1.3),
    ("GND VDD SCK SDA", 37.15, 47.6, 0.8), ("SCREEN", 37.15, 24.5, 1.0),
    ("KNOB", 103.25, 41.5, 1.0),
    ("3V3", 61.0, 51.2, 0.8), ("TX", 91.5, 51.2, 0.8), ("5V", 60.9, 99.4, 0.8), ("GND", 92.2, 100.6, 0.8),
    ("CAMERA BOARD BELOW, ITS USB AT THE BACK", 76.3, 49.4, 0.8),
]
SILK += [(c, x, y + 2.54 * k, 0.9) for x, y in ((48.5, 81.0), (48.5, 67.5), (116.5, 82.5)) for k, c in enumerate("GDS")]
# no copper under the metal tab of the three TO-220 (the tab is their drain): layer, box
TAB_KEEPOUT = [(0, 27.0, y - 2.6, 42.5, y + 7.7) for y in (81.0, 67.5)] + [(0, 95.0, 79.9, 110.5, 90.2)]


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
            x = snap(40 + big_col * 45.72)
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


def module_footprint(board, name):
    """Footprint of a module on pins: its plated holes, the first one square."""
    fp = pcbnew.FOOTPRINT(board)
    (_, (w, l), pads) = MODULE_FP[name]
    for num, (x, y) in pads.items():
        p = pcbnew.PAD(fp)
        p.SetNumber(num)
        p.SetAttribute(pcbnew.PAD_ATTRIB_PTH)
        p.SetShape(pcbnew.PAD_SHAPE_RECT if num == "1" else pcbnew.PAD_SHAPE_CIRCLE)
        p.SetSize(pcbnew.VECTOR2I(mm(2.4), mm(2.4)))
        p.SetDrillSize(pcbnew.VECTOR2I(mm(1.4), mm(1.4)))
        p.SetLayerSet(pcbnew.PAD.PTHMask())
        p.SetPos0(pcbnew.VECTOR2I(mm(x), mm(-y)))
        p.SetPosition(pcbnew.VECTOR2I(mm(x), mm(-y)))
        fp.Add(p)
    return fp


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
        fp = module_footprint(board, fpname) if fpname in MODULE_FP else \
            pcbnew.FootprintLoad(os.path.join(KICAD_FP, lib + ".pretty"), fpname)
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
    def silk_text(text, x, y, size=0.9, angle=0, layer=pcbnew.F_SilkS):
        t = pcbnew.PCB_TEXT(board)
        t.SetText(text)
        t.SetPosition(kpos(x, y))
        t.SetTextAngleDegrees(angle)
        t.SetLayer(layer)
        t.SetMirrored(layer == pcbnew.B_SilkS)
        t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
        t.SetTextThickness(mm(max(0.15, size * 0.15)))
        board.Add(t)

    def silk_box(bx0, by0, bx1, by1):
        by0, by1 = max(by0, y0 + 0.4), min(by1, y1 - 0.4)
        for a, b_ in (((bx0, by0), (bx1, by0)), ((bx1, by0), (bx1, by1)), ((bx1, by1), (bx0, by1)), ((bx0, by1), (bx0, by0))):
            sh = pcbnew.PCB_SHAPE(board)
            sh.SetShape(pcbnew.SHAPE_T_SEGMENT)
            sh.SetStart(kpos(*a))
            sh.SetEnd(kpos(*b_))
            sh.SetLayer(pcbnew.F_SilkS)
            sh.SetWidth(mm(0.15))
            board.Add(sh)

    # references with their values: in the body of the resistors, diodes and big parts
    # (hidden once soldered, in plain sight while soldering), above the others
    for fp in board.GetFootprints():
        ref, value = fp.GetReference(), fp.GetValue()
        fp.Value().SetVisible(False)
        fp.Reference().SetVisible(False)
        if ref.startswith(("H", "P", "U")) or ref in ("J2", "J3", "J5", "J6", "J7", "JP1", "SW1"):
            continue
        x, y = lid(fp.GetPosition())
        if ref in ("Q6", "Q7"):
            silk_text("%s AO3401A" % ref, x - 2.5, y + 2.9, 0.8, 0, pcbnew.B_SilkS)
            silk_text("INSTEAD OF %s" % {"Q6": "Q1", "Q7": "Q4"}[ref], x - 2.5, y - 2.9, 0.8, 0, pcbnew.B_SilkS)
            continue
        ctr = {p.GetNumber() or "tab": lid(p.GetPosition()) for p in fp.Pads()}
        mx, my = (ctr["1"][0] + ctr["2"][0]) / 2, (ctr["1"][1] + ctr["2"][1]) / 2
        if ref[0] == "R":
            silk_text(ref + " " + value, mx, my, 0.8)
        elif value.startswith(("1N", "PL")) or ref in ("D1", "D2"):
            vertical = abs(ctr["1"][0] - ctr["2"][0]) < 0.1
            if ref == "D9":
                silk_text("D9 " + value, x + 3.24, y + 4.2, 0.8)
            elif ref in ("D1", "D2"):
                silk_text(ref + {"D1": " CHG", "D2": " FULL"}[ref], mx, my - 2.9, 0.8)
            elif vertical:
                silk_text(ref + " " + value, mx - 2.0, my + 1.2, 0.8, 90)
            else:
                silk_text(ref + " " + value, mx + 1.0, my + (2.1 if value == "1N5819" else 1.8), 0.8)
        elif ref[0] == "C" and "10V" in value:
            silk_text(ref + " " + value.split()[0], mx, my + (4.1 if ref == "C4" else -4.1), 0.8)
        elif ref[0] == "C":
            if ref == "C5":
                silk_text(ref, mx, my, 0.8)
                silk_text(value, mx + 5.3, my, 0.8)
            else:
                silk_text(ref + " " + value, mx, my + 1.9, 0.8)
        elif ref in ("Q1", "Q3", "Q4"):
            silk_text(ref + " " + value, ctr["2"][0] - 9.2, ctr["2"][1], 0.9)
        elif ref[0] == "Q":
            silk_text(ref + " " + value, ctr["2"][0], ctr["2"][1] + 3.4, 0.8)
        elif ref == "BZ1":
            silk_text("BZ1", mx, my, 1.0)
    for name, *box in MODULES + [("", *OLED_BOX)]:
        silk_box(*box)
        silk_text(name, (box[0] + box[2]) / 2, (box[1] + box[3]) / 2, 1.3, 90)
    for args in SILK:
        silk_text(*args)
    return board, nets


def add_keepouts(board):
    """No ground copper under the tabs of the TO-220 (the router keeps its tracks out as well)."""
    for _, x0, y0, x1, y1 in TAB_KEEPOUT:
        z = pcbnew.ZONE(board)
        z.SetIsRuleArea(True)
        z.SetDoNotAllowCopperPour(True)
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(True)
        z.SetDoNotAllowPads(False)
        z.SetDoNotAllowFootprints(False)
        z.SetLayer(pcbnew.F_Cu)
        o = z.Outline()
        o.NewOutline()
        for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
            o.Append(kpos(x, y))
        board.Add(z)


def add_ground_zones(board, nets):
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        z = pcbnew.ZONE(board)
        z.SetLayer(layer)
        z.SetNet(nets["GND"])
        z.SetLocalClearance(mm(0.3))
        z.SetMinThickness(mm(0.25))
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
        z.SetThermalReliefGap(mm(0.3))
        z.SetThermalReliefSpokeWidth(mm(0.5))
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


def track_width(net):
    return 1.2 if net in ("VBUS", "VBAT", "BATT_P", "BATT_N", "VSYS", "VSW", "+5V", "ESP_5V") else \
        0.8 if net in ("LED_K", "BUZ_K", "GND") else 0.4


def route(pcb_path):
    """Tracks, ground vias, ground areas, then the design rules of KiCad."""
    from autoroute import Router
    board = pcbnew.LoadBoard(pcb_path)
    box = (PCB_X0, 200.0 - PCB_Y0 - PCB_L, PCB_X0 + PCB_W, 200.0 - PCB_Y0)
    keep = [(l, x0, 200.0 - y1, x1, 200.0 - y0) for l, x0, y0, x1, y1 in TAB_KEEPOUT]
    r = Router(board, box, track_width, lambda n: 0.25, keep)
    if not r.run():
        return False
    r.write()
    print("ground vias:", r.stitch())
    board.Save(pcb_path)
    board = pcbnew.LoadBoard(pcb_path)
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    board.Save(pcb_path)
    report = os.path.join(HERE, "drc.rpt")
    pcbnew.WriteDRCReport(board, report, pcbnew.EDA_UNITS_MILLIMETRES, True)
    text = open(report).read()
    import re
    kinds = re.findall(r"^\[(\w+)\]", text, re.M)
    bad = [k for k in kinds if not k.startswith(("silk_", "lib_", "starved_", "text_"))]
    print("design rules:", bad or "no copper, hole or connection error")
    if bad:
        sys.exit("the board has errors, see drc.rpt: no Gerber file written")
    os.remove(report)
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
    run(["kicad-cli", "pcb", "export", "drill", "--format", "excellon", "--excellon-separate-th", "-o", gerb + "/", pcb_path])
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


def plan(pcb_path):
    """A4 page with the board at 1:1, to lay the parts on before ordering."""
    import re
    import cairosvg
    fab = os.path.join(HERE, "fabrication")
    svg = os.path.join(fab, "plan.svg")
    run(["kicad-cli", "pcb", "export", "svg", "--black-and-white", "--layers", "F.SilkS,F.Mask,Edge.Cuts",
         "--page-size-mode", "2", "--exclude-drawing-sheet", "-o", svg, pcb_path])
    s = open(svg).read()
    os.remove(svg)
    box = re.search(r'viewBox="([^"]+)"', s)[1]
    w, h = (float(v) for v in box.split()[2:])
    inner = s[s.index(">", s.index("<svg")) + 1:s.rindex("</svg>")]
    page = ('<svg xmlns="http://www.w3.org/2000/svg" width="210mm" height="297mm" viewBox="0 0 210 297">'
            '<rect width="210" height="297" fill="white"/><g font-family="DejaVu Sans" fill="black">'
            '<text x="15" y="20" font-size="6">Reef colorimeter - plan 1:1</text><text x="15" y="28" font-size="3.6">'
            'Print at 100 %% (no scaling). Check the bar with a ruler, then lay your parts on the plan.</text>'
            '<text x="100" y="52" font-size="4">100 mm</text></g>'
            '<path stroke="black" stroke-width="0.3" d="M55 45H155M55 42V48M155 42V48"/>'
            '<svg x="%.3f" y="65" width="%.4f" height="%.4f" viewBox="%s">%s</svg></svg>' % (105 - w / 2, w, h, box, inner))
    cairosvg.svg2pdf(bytestring=page.encode(), write_to=os.path.join(fab, NAME + "_plan_1-1.pdf"))


# What to buy, clearer than the value printed on the board: value -> (description, note)
BUY = {
    "BUZZER_12085": ("Passive magnetic buzzer 12 x 8.5 mm, 16 ohm, pins 7.6 mm apart", ""),
    "100u 10V": ("Electrolytic capacitor 100 uF, 10 V or more, 6.3 x 11 mm, pitch 2.5 mm", ""),
    "220u 10V": ("Electrolytic capacitor 220 uF, 10 V, 6.3 x 11 mm, pitch 2.5 mm", "11.5 mm high at most"),
    "100n": ("Ceramic disc capacitor 100 nF, 16 V or more, pitch 5 mm", ""),
    "RED_CHARGING": ("LED 3 mm red", "optional"),
    "GREEN_FULL": ("LED 3 mm green", "optional"),
    "1N5819": ("Schottky diode 1N5819, DO-41", ""),
    "1N4148": ("Diode 1N4148, DO-35", "D8 only with D9"),
    "PL9823-F5": ("Addressable RGB LED PL9823-F5, 5 mm", "optional"),
    "BATTERY": ("JST PH connector S2B-PH-K, 2 pins, right angle", "and its plug with wires"),
    "LED_STRIP": ("JST PH connector S2B-PH-K, 2 pins, right angle", "and its plug with wires"),
    "OLED_0.96": ("Female header 1 x 4, pitch 2.54 mm, 8.5 mm high", ""),
    "ESP_ROW_MINUS": ("Female header 1 x 20, pitch 2.54 mm, 8.5 mm high", "bottom side"),
    "ESP_ROW_PLUS": ("Female header 1 x 20, pitch 2.54 mm, 8.5 mm high", "bottom side"),
    "ALWAYS_ON": ("Pin header 1 x 2 and a jumper", "optional: bypass of the power switch"),
    "PN2222A": ("NPN transistor PN2222A, TO-92 (E B C)", "a P2N2222A has its pins the other way round"),
    "IRLZ44N": ("N-channel MOSFET IRLZ44N, TO-220", "the L matters: not an IRFZ44N"),
    "NDP6020P": ("P-channel MOSFET NDP6020P, TO-220", "no longer made, old stock; or Q6 and Q7"),
    "AO3401A": ("P-channel MOSFET AO3401A, SOT-23", "only in place of Q1 and Q4, never both"),
    "EC11": ("Rotary encoder EC11 with push button, vertical, 20 mm shaft", "and a knob of 16 mm at most"),
}
# not soldered as parts of the schematic
MODULES_BOM = [
    ("Freenove ESP32-S3-WROOM CAM (FNK0085), with its pins", 1, ""),
    ("OLED screen 0.96 in, SSD1306, I2C, pins GND VDD SCK SDA", 1, "24.7 x 27 mm"),
    ("TP4056 USB-C charger module WITH protection (pads OUT and B)", 1, "17.5 x 28 mm, USB-C in the middle of the short side"),
    ("MT3608 step-up module, USB-C version", 1, "17.5 x 30 mm, set to 5.2 V first"),
    ("LiPo cell 3.7 V, 2000 mAh (103450)", 1, "check the polarity of its plug"),
    ("White LED strip, 5 V (COB, high CRI)", 1, "4 pieces in a square"),
    ("Knob for a 6 mm shaft, 16 mm or less", 1, ""),
    ("M3 x 8 self-tapping screw", 12, "6 board, 4 panel, 2 clamp"),
    ("Male pin strip, 2.54 mm, 10 pins", 1, "cut one by one: 6 under the charger, 4 under the step-up"),
]


def write_bom(fab):
    """Everything to buy: parts of the board, then modules and hardware."""
    groups = {}
    for ref, value, lib_id, footprint, pins, place, lcsc in PARTS:
        if ref.startswith("H") or ref in ("U1", "U2", "P5"):        # modules below; P5: two holes for wires
            continue
        text, note = BUY.get(value, ("Resistor %s, 1/4 W, 6.3 mm body" % value, ""))
        groups.setdefault((text, note), []).append(ref)
    with open(os.path.join(fab, NAME + "_bom.csv"), "w") as f:
        f.write("Quantity,Part,Designator,Note\n")
        for (text, note), refs in groups.items():
            refs.sort(key=lambda x: (x.rstrip("0123456789"), int(x.lstrip("ABCDEFGHIJKLMNOPQRSTUVWXYZ"))))
            f.write('%d,"%s","%s","%s"\n' % (len(refs), text, " ".join(refs), note))
        for text, n, note in MODULES_BOM:
            f.write('%d,"%s","","%s"\n' % (n, text, note))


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
    add_keepouts(board)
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
    plan(pcb_path)
    pictures(pcb_path, sch_path)
    print("routed" if routed else "not routed", "->", pcb_path)


if __name__ == "__main__":
    main()
