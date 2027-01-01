# -*- coding: utf-8 -*-
"""
Parametric reef colorimetry chamber: fixed ESP32-S3 camera, hood without floor and a
sliding sled (floor + front door) that carries the vial (FreeCAD, headless or GUI).

Run:
    freecadcmd cad/generate_chamber.py

Optional environment variables:
    CHAMBER_OUT     output directory (default: this script's directory)
    CHAMBER_PARAMS  comma separated overrides, e.g. "vial_d=32,lens_height=180"

Outputs (in CHAMBER_OUT):
    reef_colorimeter_chamber.FCStd   editable parametric model (spreadsheet "Params")
    exports/step/<part>.step         one STEP per part, assembled orientation (origin at min corner)
    exports/stl/<part>.stl           one STL per part, PRINT orientation (hood and hat upside down)
    exports/step/assembly.step       whole assembly in place (vial plate only)

Conventions:
    - Units are millimetres, Z is up, the model is built in assembled position.
    - The table is Z = 0. The sled slides along Y, the front of the box is the -Y side.
    - Every dimension is driven by an alias of the spreadsheet "Params".
      Inputs are blue cells, derived values are grey cells (formulas).
"""
import math
import os
import re
import sys

import FreeCAD as App
import Part

# --------------------------------------------------------------------------
# Parameter table: ("#", title) = section header, (alias, value, comment) = input
# --------------------------------------------------------------------------
INPUTS = [
    ("#", "Test vial (stands upright in a round recess, seen from above)"),
    ("vial_d", 30.6, "Outer diameter of the vial base"),
    ("vial_top_d", 32.0, "Outer diameter at the top / cap (used for the door clearance check)"),
    ("vial_h", 69.0, "Total vial height"),
    ("vial_clr", 0.4, "Radial clearance of the recess around the vial base"),
    ("vial_depth", 2.5, "Depth of the centring recess in the vial plate"),
    ("vial2_d", 27.4, "Second vial type: outer diameter of the base (same centre, deeper step)"),
    ("vial2_h", 57.0, "Second vial type: total height"),
    ("vial2_step", 2.0, "Second vial type: its recess goes this much deeper than the first one"),

    ("#", "Colour cards (calibration plates, one per kit; the card lies flat, printed side up)"),
    ("rs_w", 110.0, "Red Sea card width (X)"),
    ("rs_h", 75.0, "Red Sea card height (Y)"),
    ("co_w", 100.0, "Colombo card width (X)"),
    ("co_h", 85.0, "Colombo card height (Y)"),
    ("card_t", 1.0, "Card thickness"),
    ("card_clr", 0.6, "Total clearance added to the card size in its pocket"),

    ("#", "Layout and optics"),
    ("wit_w", 20.0, "Grey witness patch size X (matte grey card glued in a pocket of the vial plate)"),
    ("wit_h", 20.0, "Grey witness patch size Y"),
    ("wit_gap", 8.0, "Gap between the vial recess and each witness patch (Y)"),
    ("wit_depth", 0.8, "Witness pocket depth (patch thickness)"),
    ("pad_x", 15.0, "Free margin around the content, X side"),
    ("pad_y", 12.0, "Free margin around the content, Y side"),
    ("lens_height", 170.0, "Plate top surface -> camera lens plane"),
    ("cam_fov_long", 53.0, "Camera FOV along the LONG image side (deg), the long side runs along X"),
    ("cam_fov_short", 42.0, "Camera FOV along the SHORT image side (deg), runs along Y"),
    ("min_focus", 100.0, "Closest focus distance of the camera lens (OV5640 AF about 100; OV2640 is adjustable)"),
    ("aperture_d", 34.0, "View aperture in the diffuser and inner diameter of the camera tube"),

    ("#", "Shell"),
    ("wall_t", 6.0, "Hood and frame wall thickness"),
    ("floor_t", 3.0, "Sled floor thickness"),
    ("lid_t", 4.0, "Lid thickness"),
    ("rib_w", 1.6, "Light-trap rib width (hat rib, sled locating rim)"),
    ("rib_h", 2.0, "Light-trap rib height"),
    ("clr", 0.25, "Generic fit clearance between printed parts"),

    ("#", "Sled (floor + front door, slides in from the front, -Y side)"),
    ("floor_lap", 3.0, "Overlap of the sled floor under the side and back walls (light trap)"),
    ("door_clr", 10.0, "Free height between the vial top and the top of the doorway"),
    ("panel_t", 3.0, "Thickness of the door flange (sits in a recess of the hood front face)"),
    ("panel_m", 6.0, "Overlap of the door flange above the doorway (light trap)"),
    ("panel_sh", 2.0, "Shoulder kept on the hood side walls around the door flange"),
    ("tab_w", 50.0, "Pull tab width"),
    ("tab_len", 18.0, "Pull tab length in front of the door"),
    ("tab_lip", 5.0, "Height of the lip at the end of the pull tab"),

    ("#", "Sled switch: a reed switch in the back wall of the hood, closed by a magnet under the sled floor"),
    ("sled_switch", 1.0, "OPTION, applied when the script is run. 1 = pocket for the reed switch, groove for its wires, pocket for the magnet; 0 none"),
    ("sw_off", 20.0, "Groove of the switch on the back wall: distance from the camera axis (X)"),
    ("reed_l", 20.0, "Reed switch pocket: length (a glass reed of 2 x 14 mm, plus 3 mm at each end for its leads and their solder joints)"),
    ("reed_w", 2.8, "Reed switch pocket and wire groove: width (glass diameter + 0.6; 3 mm at most: its end is bridged when printed)"),
    ("reed_depth", 3.6, "Reed switch pocket: depth in the back wall (the glass, and the wire of its lower lead over it)"),
    ("wire_depth", 1.1, "Depth of the groove that takes the two wires, side by side, up to the deck"),
    ("mag_d", 10.0, "Magnet: diameter (neodymium disc of 10 x 2 mm; 8 x 2 works closer to the limit)"),
    ("mag_t", 2.0, "Magnet: thickness"),
    ("mag_edge", 1.0, "Floor left between the magnet and the back edge of the sled"),

    ("#", "Engraving of the calibration plates (under the card, to tell the kits apart)"),
    ("engrave_d", 0.6, "Engraving depth in the floor of the card pocket"),
    ("text_h", 14.0, "Height of the engraved kit name (letters); applied when the script is run"),

    ("#", "Lighting (LED plenum above a diffuser sheet)"),
    ("strip_w", 8.0, "LED strip width (glued on the inner wall of the frame)"),
    ("plenum_margin", 6.0, "Extra frame height above/below the strip"),
    ("diff_t", 0.8, "Diffuser sheet thickness (natural PLA or opal acrylic)"),
    ("cable_d", 6.0, "Cable hole diameter in the frame (+Y wall)"),

    ("#", "ESP32-S3 camera board (Freenove ESP32-S3-WROOM CAM as measured: camera down on its holder, pins up, USB at the back)"),
    ("board_l", 50.9, "Board length (Y), without the antenna"),
    ("board_w", 28.15, "Board width (X)"),
    ("board_t", 1.6, "Board thickness (the circuit alone)"),
    ("comp_h", 3.2, "Height of the module shield AND of the USB sockets over the board: both rest on the holder"),
    ("shield_w", 15.9, "Module shield: width (X)"),
    ("ant_w", 18.0, "Antenna (the end of the module that sticks out of the board): width"),
    ("ant_l", 6.7, "Antenna: how far it sticks out"),
    ("lens_a", 11.85, "Lens centre: distance from the antenna end of the board (its -Y end)"),
    ("lens_b", 14.075, "Lens centre: distance from the -X edge of the board"),
    ("cam_sq", 8.1, "Camera: side of its square base"),
    ("cam_sq_h", 2.5, "Camera: height of the square base. MEASURE IT: with cam_play it sets how deep the camera seat is"),
    ("cam_h", 6.0, "Camera: total height, lens included"),
    ("cam_barrel_d", 7.6, "Camera: widest diameter of its round part, above the square base"),
    ("cam_play", 0.3, "Free height left for the camera between its seat and the shield above it"),
    ("cam_lead", 1.8, "Extra length of the camera pocket towards the USB end: the camera swings in from there when the board is folded down"),
    ("flex_w", 6.0, "Camera ribbon: width (it leaves the camera towards the USB end)"),
    ("usb_pitch", 11.3, "USB sockets: distance between their centres"),
    ("usb_w", 9.0, "USB socket: width"),
    ("usb_l", 6.5, "USB socket: length on the board"),
    ("usb_out", 1.2, "USB socket: how far it sticks out of the board"),
    ("plug_w", 13.0, "USB plug: width of its moulded body (the back stops of the holder stay clear of it)"),
    ("hold_clr", 0.35, "Clearance between the board and the stops of its holder"),
    ("hold_base", 1.2, "Board holder: thickness of its base"),
    ("hold_floor", 1.0, "Board holder: thickness left under the camera seat"),
    ("hook_reach", 1.4, "Board holder: how far its two hooks reach over the antenna (1.5 at most: printed without support)"),
    ("clamp_post", 7.0, "Board holder: width of the two posts the clamp is screwed on"),
    ("clamp_t", 3.2, "Clamp: thickness of its bar over the USB plugs"),
    ("clamp_lip", 1.3, "Clamp: how far its lip reaches onto the back of the board (on the Freenove board the solder of the USB sockets starts 1.4 mm from the edge)"),
    ("pin_d", 2.0, "Locating pins (two bits of 1.75 mm filament): diameter of their holes in the holder and in the lid"),
    ("pin_depth", 3.0, "Locating pins: depth of their holes in the lid (blind: the lid stays light-tight)"),
    ("mark_w", 0.8, "Outline of the parts glued on the lid, engraved in it: width of the groove"),
    ("mark_d", 0.5, "Outline engraved in the lid: depth of the groove"),
    ("board_clr", 0.4, "Clearance around the battery and the charger board in their pockets"),
    ("rim_t", 2.0, "Wall thickness of the battery tray and of the charger pocket"),
    ("rim_h", 4.0, "Height of those walls"),
    ("lens_hole_d", 12.5, "Hole in the lid under the camera"),
    ("usb_notch", 26.0, "Width of the cable notch in the back wall of the deck (wide enough for either USB socket)"),

    ("#", "Top deck: cover over the electronics, with a control panel (screen, buttons, LED), sound and battery"),
    ("deck_screen", 1.0, "OPTION, applied when the script is run. Screen: 0 none, 1 = 0.96 in SSD1306, 2 = 0.91 in SSD1306, 3 = 1.3 in SH1106"),
    ("deck_buttons", 3.0, "OPTION. Number of buttons on the panel: 0 to 3"),
    ("deck_button_type", 3.0, "OPTION. 1 = keyboard switches (Cherry MX style, snap in a square hole), 2 = round panel-mount push buttons, 3 = one rotary encoder (EC11) with its push button, nutted on the panel (deck_buttons is then ignored)"),
    ("deck_leds", 1.0, "OPTION. LED holes in the panel: 0, 1 or 3"),
    ("deck_sound", 1.0, "OPTION. 0 none, 1 = buzzer, 2 = small speaker"),
    ("deck_battery", 1.0, "OPTION. 0 none, 1 = tray for a flat battery, pocket for its charger board and charger port in the back wall, 2 = tray only (board with its own charger)"),
    ("deck_power", 1.0, "OPTION, with deck_battery = 1. 1 = power and light modules placed on the lid: step-up board, relay of the light, cable duct (and the port: see usbc_panel); 2 = the main board of pcb/ plugged on the camera board, on a socle, and the USB-C panel socket; 0 = none (the charger board's own port, in a notch of the back wall)"),
    ("usbc_panel", 0.0, "OPTION, with deck_power = 1. 0 = the USB-C socket of the charger board is the port: it sticks out a little past the back face, in a notch of the deck; 1 = a USB-C panel socket in a mount of its own, wired to the charger board"),
    ("led_cable", 1.0, "OPTION. Wires of the LED strip: 1 = through a hole in the lid, into the deck (beside the relay); 0 = through the back wall of the hat, outside"),
    ("deck_wall", 2.0, "Deck wall thickness"),
    ("deck_top_t", 2.4, "Deck top thickness"),
    ("deck_h", 34.0, "Free height inside the deck, above the lid"),
    ("deck_skirt", 5.0, "Height of the skirt that goes down around the hat"),
    ("deck_clr", 0.3, "Clearance between the skirt and the hat"),
    ("deck_rest", 6.0, "Size of the four corner blocks that stand on the lid"),
    ("ctl_w", 124.0, "Control panel width (X); the panel lies on the deck top, held by four screws"),
    ("ctl_d", 50.0, "Control panel depth (Y)"),
    ("ctl_t", 2.4, "Control panel thickness"),
    ("ctl_lap", 6.0, "Overlap of the panel on the deck around the opening"),
    ("ctl_front", 8.0, "Distance from the front face of the hat to the panel"),
    ("screw_pilot_d", 2.6, "Pilot hole in the deck for the panel screws (M3 self-tapping)"),
    ("screw_clear_d", 3.4, "Clearance hole in the panel"),
    ("boss_h", 5.0, "Height of the screw bosses under the deck top"),
    ("oled096_pcb_w", 24.7, "0.96 in module: board width, along its row of pins (GM009605 v4.3: 24.7 x 27; it varies with the maker)"),
    ("oled096_pcb_h", 27.0, "0.96 in module: board height"),
    ("oled096_hole_px", 20.0, "0.96 in module: distance between its mounting holes along the row of pins (measured 20); 0 = no holes, a frame locates the board"),
    ("oled096_hole_py", 22.0, "0.96 in module: distance between its mounting holes across (measured 22)"),
    ("scr_glass_t", 1.5, "0.96 in module: thickness of the glass on its board, height of the posts the board is screwed on (the glass then touches the panel)"),
    ("scr_post_d", 3.6, "0.96 in module: diameter of those posts (the glass starts 2.5 mm from the centre of a hole)"),
    ("scr_pilot_d", 1.6, "Pilot hole of the M2 self-tapping screws of the screen (M2 x 4)"),
    ("oled096_win_w", 23.0, "0.96 in module: window width (lit area 21.7 x 10.9)"),
    ("oled096_win_h", 12.2, "0.96 in module: window height"),
    ("oled096_win_d", 1.0, "0.96 in module: lit area centre, offset from the board centre (the centre of its holes) towards the pins"),
    ("oled091_pcb_w", 38.2, "0.91 in module: board length"),
    ("oled091_pcb_h", 12.4, "0.91 in module: board height"),
    ("oled091_win_w", 23.6, "0.91 in module: window width (lit area 22.4 x 5.6)"),
    ("oled091_win_h", 6.8, "0.91 in module: window height"),
    ("oled091_win_d", 2.0, "0.91 in module: lit area centre, offset from the board centre away from the pins"),
    ("oled130_pcb_w", 35.6, "1.3 in module: board width"),
    ("oled130_pcb_h", 33.6, "1.3 in module: board height"),
    ("oled130_win_w", 30.6, "1.3 in module: window width (lit area 29.4 x 14.7)"),
    ("oled130_win_h", 15.9, "1.3 in module: window height"),
    ("oled130_win_d", 2.0, "1.3 in module: lit area centre, offset from the board centre towards the pins"),
    ("scr_clr", 0.3, "Clearance around the screen board in its frame"),
    ("scr_rim_t", 1.2, "Thickness of the frame that locates the screen board under the panel"),
    ("scr_rim_h", 3.0, "Height of that frame"),
    ("mx_cut", 14.0, "Keyboard switch: square hole"),
    ("mx_plate_t", 1.5, "Keyboard switch: plate thickness its clips need (the panel is thinned around the hole)"),
    ("rbtn_d", 12.2, "Round push button: hole diameter (12 mm buttons; 16.2 for 16 mm ones)"),
    ("btn_pitch", 19.05, "Distance between two buttons (one keyboard key)"),
    ("btn_edge", 10.0, "First button centre, from the edge of the panel opening"),
    ("led_d", 5.2, "LED hole (5 mm LED; a PL9823 is a 5 mm addressable RGB LED)"),
    ("enc_d", 7.4, "Rotary encoder (EC11): hole of its M7 bushing"),
    ("enc_lug_r", 6.0, "Rotary encoder: distance from the shaft to its anti-rotation lug (the ring cut for it under the panel goes 1.3 mm either side)"),
    ("enc_lug_depth", 1.2, "Rotary encoder: depth of that ring under the panel (0 = none: cut the lug off)"),
    ("enc_body", 12.6, "Rotary encoder: width of its square body (for the checks)"),
    ("enc_h", 12.0, "Rotary encoder: depth of its body and pins under the panel (for the checks)"),
    ("led_pitch", 9.0, "Distance between LED holes"),
    ("buzzer_d", 12.2, "Buzzer: diameter of its seat (12 mm buzzers, 8.5 mm high)"),
    ("buzzer_h", 6.0, "Buzzer: height of the ring that holds it under the deck top"),
    ("sound_hole_d", 2.5, "Sound holes"),
    ("speaker_d", 28.3, "Speaker: diameter of its seat"),
    ("sound_x", 20.0, "Buzzer / speaker centre, from the right face of the hat"),
    ("sound_y", 30.0, "Buzzer / speaker centre, from the back face of the hat"),
    ("batt_l", 54.0, "Battery length (Y) (a 103450 LiPo is 52 x 35 x 10)"),
    ("batt_w", 36.0, "Battery width (X)"),
    ("batt_edge", 8.0, "Battery tray: distance from the left and back faces of the hat"),
    ("chg_board_l", 28.0, "Charger board: length, without its USB-C socket (a TP4056 USB-C board is 28 to 29 x 17.5 mm; measured 28)"),
    ("chg_board_w", 17.5, "Charger board: width"),
    ("chg_w", 12.0, "Charger port: width of the notch (USB-C plug)"),
    ("chg_h", 7.0, "Charger port: height of the notch above the lid"),

    ("#", "Power and light modules on the lid (deck_power = 1), each on a part glued on the lid"),
    ("usbc_hole_w", 13.7, "USB-C panel socket: hole width (measured 13.5, plus clearance)"),
    ("usbc_hole_h", 5.65, "USB-C panel socket: hole height (measured 5.45, plus clearance)"),
    ("usbc_flange_w", 17.7, "USB-C panel socket: width of its front flange"),
    ("usbc_flange_h", 9.4, "USB-C panel socket: height of its front flange"),
    ("usbc_panel_t", 1.6, "USB-C panel socket: thickness of the wall its clips snap on (1.2 to 2 mm for most snap-in sockets)"),
    ("usbc_x", 44.0, "USB-C panel socket: centre X (between the charger board and the camera board)"),
    ("usbc_z", 7.0, "USB-C panel socket: centre height above the lid"),
    ("boost_l", 30.0, "Step-up board (MT3608 with a USB-C input): length (measured 30 x 17.5 mm; the boards with a micro-USB input are 36 x 17)"),
    ("boost_w", 17.5, "Step-up board: width"),
    ("boost_dx", 1.2, "Step-up board: X of its left end, from the left side of the board holder (it lies in front of the camera board)"),
    ("boost_y0", 9.5, "Step-up board: Y of its front side"),
    ("boost_gap", 4.0, "Step-up board: room between its pocket and the cable duct behind it (the screw of its trimmer sticks out about 3 mm on that side)"),
    ("relay_holes", 4.0, "OPTION. Holes of the relay board: 4 = one in each corner (1-channel board with a JQC3F relay, screw terminal at one end, S + - pins at the other); 2 = two at the end of the control pins (slim SRD-05VDC board with optocoupler: 35.2 x 16.2 x 19.12 mm, holes 1.8 mm, 12 mm apart, 2 mm from the end)"),
    ("relay_l", 34.0, "Relay board: length, terminal to pins, without the pins (ESTIMATED from a photo: MEASURE IT)"),
    ("relay_w", 26.0, "Relay board: width (ESTIMATED: MEASURE IT)"),
    ("relay_h", 18.5, "Relay board: total height (board and relay)"),
    ("relay_hole_d", 3.0, "Relay board: diameter of its holes"),
    ("relay_hole_pitch", 20.0, "Relay board: distance between two holes across the board (relay_holes = 2: the two holes)"),
    ("relay_hole_edge", 3.0, "Relay board: distance from the centre of a hole to the end of the board (and, relay_holes = 4, to its side)"),
    ("relay_lift", 3.0, "Relay board: height of its posts (room for the solder under the board)"),
    ("relay_dx", 2.2, "Relay board: X of its left side, from the right arm of the cable duct (the relay stands at the end of that arm)"),
    ("relay_y0", 64.0, "Relay board: Y of its control-pin end (the screw terminal is at the back)"),
    ("duct_w", 3.4, "Cable duct: inner width (four wires of AWG 24)"),
    ("duct_h", 6.0, "Cable duct: height"),
    ("duct_wall", 1.0, "Cable duct: wall and floor thickness"),
    ("duct_lip", 0.7, "Cable duct: how far its retaining tabs reach over the channel"),

    ("#", "Main board of pcb/ (deck_power = 2): it plugs on the pins of the camera board and carries the screen, the knob and the charger; keep these in step with pcb/generate_pcb.py"),
    ("pcb_x0", 24.0, "Main board: X of its left edge (it reaches over the battery)"),
    ("pcb_y0", 22.0, "Main board: Y of its front edge (under the control panel)"),
    ("pcb_w", 100.0, "Main board: width"),
    ("pcb_l", 100.0, "Main board: length"),
    ("pcb_t", 1.6, "Main board: thickness"),
    ("pcb_hx0", 51.8, "Main board: X of its two left holes (M3)"),
    ("pcb_hx1", 102.0, "Main board: X of its two right holes"),
    ("pcb_hy0", 53.0, "Main board: Y of its two middle holes"),
    ("pcb_hy1", 107.0, "Main board: Y of its two back holes"),
    ("pcb_fx0", 57.0, "Main board: X of its front left hole"),
    ("pcb_fx1", 119.5, "Main board: X of its front right hole"),
    ("pcb_fy", 26.5, "Main board: Y of its two front holes"),
    ("hdr_h", 8.5, "Female headers under the main board: height of their body (8.5 mm for the usual ones; measure yours)"),
    ("pcb_bz_x", 109.5, "Main board: X of the centre of its buzzer (BUZZER_XY of pcb/generate_pcb.py)"),
    ("pcb_bz_y", 100.3, "Main board: Y of the centre of its buzzer"),
    ("pcb_ctl_y", 33.0, "Main board: Y of the centre of the screen board, of the knob and of the state LED"),
    ("pcb_oled_x", 37.15, "Main board: X of the centre of the screen board"),
    ("pcb_knob_x", 103.25, "Main board: X of the shaft of the knob"),
    ("pcb_rgb_x", 69.7, "Main board: X of the state LED"),
    ("pcb_knob_hole", 18.0, "Main board: hole of the panel the knob itself goes through (knob diameter + 2; 16 mm knob)"),
    ("pcb_win_play", 0.8, "Main board: the window of the screen is larger by this on each side (the screen is held by its pins)"),
    ("pcb_win_step", 1.3, "Main board: the upper half of that window is wider still by this on each side, to read the screen from the front"),
    ("pcb_chg_x", 36.75, "Main board: X of the USB-C socket of the charger module"),
    ("pcb_chg_w", 13.0, "Main board: width of the notch of the deck for the USB-C plug"),
    ("pcb_pins", 2.54, "Main board: height of the charger and step-up modules above it (the base of their pins)"),
    ("pcb_cled_x0", 56.77, "Main board: X of the red charge LED (3 mm)"),
    ("pcb_cled_x1", 62.77, "Main board: X of the green charge LED"),
    ("pcb_cled_y", 115.0, "Main board: Y of the two charge LEDs"),
    ("socle_post_d", 5.0, "Socle of the main board: diameter of its six posts"),
]

# Derived values: (alias, formula, comment). Use ";" as FreeCAD argument separator.
DERIVED = [
    ("vial_pr", "vial_d / 2 + vial_clr", "Radius of the vial recess"),
    ("vial2_pr", "vial2_d / 2 + vial_clr", "Radius of the second, deeper vial recess"),
    ("rs_pw", "rs_w + card_clr", "Red Sea card pocket width"),
    ("rs_ph", "rs_h + card_clr", "Red Sea card pocket height"),
    ("co_pw", "co_w + card_clr", "Colombo card pocket width"),
    ("co_ph", "co_h + card_clr", "Colombo card pocket height"),
    ("cmax_pw", "max(rs_pw; co_pw)", "Largest card pocket width"),
    ("cmax_ph", "max(rs_ph; co_ph)", "Largest card pocket height"),
    ("wit_dy", "vial_pr + wit_gap + wit_h / 2", "Witness patch centre offset from the vial axis (Y, both sides)"),
    ("content_x", "max(cmax_pw; wit_w; 2 * vial_pr)", "Content block size X"),
    ("content_y", "max(cmax_ph; 2 * (wit_dy + wit_h / 2))", "Content block size Y"),
    ("inner_x", "content_x + 2 * pad_x", "Cavity size X"),
    ("inner_y", "content_y + 2 * pad_y", "Cavity size Y"),
    ("outer_x", "inner_x + 2 * wall_t", "Outer size X"),
    ("outer_y", "inner_y + 2 * wall_t", "Outer size Y"),
    ("plate_t", "vial_depth + vial2_step + 3.5", "White plate thickness"),
    ("frame_h", "strip_w + plenum_margin", "Light frame height"),
    ("body_h", "lens_height - frame_h - lid_t + floor_t + plate_t", "Hood height (table to wall top)"),
    ("rib_e", "(wall_t - rib_w) / 2", "Rib offset from the outer face"),
    ("z_ref", "floor_t + plate_t", "Z of the plate top surface (measurement plane)"),
    ("frame_z", "body_h", "Z of the hat bottom"),
    ("lid_z", "body_h + frame_h", "Z of the lid bottom"),
    ("lens_z", "lid_z + lid_t", "Z of the lid top = camera lens plane"),
    ("cx", "outer_x / 2", "Camera axis X (vial axis and card centre)"),
    ("cy", "outer_y / 2", "Camera axis Y (vial axis and card centre)"),
    ("sheet_x", "outer_x - 2 * (rib_e + rib_w + clr)", "Diffuser sheet size X"),
    ("sheet_y", "outer_y - 2 * (rib_e + rib_w + clr)", "Diffuser sheet size Y"),
    ("rs_x0", "cx - rs_pw / 2", "Red Sea pocket X origin (card centred on the axis)"),
    ("rs_y0", "cy - rs_ph / 2", "Red Sea pocket Y origin"),
    ("co_x0", "cx - co_pw / 2", "Colombo pocket X origin"),
    ("co_y0", "cy - co_ph / 2", "Colombo pocket Y origin"),
    ("wit_x0", "cx - wit_w / 2", "Witness pockets X origin"),
    ("wit_ya", "cy + wit_dy - wit_h / 2", "Witness pocket +Y origin"),
    ("wit_yb", "cy - wit_dy - wit_h / 2", "Witness pocket -Y origin"),
    ("door_z", "z_ref - vial_depth + vial_h + door_clr", "Z of the top of the doorway"),
    ("panel_h", "door_z + panel_m", "Door flange height"),
    ("floor_x0", "wall_t - floor_lap + clr", "Sled floor X origin"),
    ("floor_w", "outer_x - 2 * floor_x0", "Sled floor width"),
    ("floor_len", "outer_y - wall_t + floor_lap - clr - panel_t", "Sled floor length behind the door flange"),
    ("plate_o", "wall_t + 2 * clr + rib_w", "Offset of the white plate from the outer faces"),
    ("plate_x", "outer_x - 2 * plate_o", "White plate size X"),
    ("plate_y", "outer_y - 2 * plate_o", "White plate size Y"),
    ("bd_x0", "cx - lens_b", "Board X origin (the lens is on the camera axis)"),
    ("bd_y0", "cy - lens_a", "Board Y origin: its antenna end"),
    ("bd_xc", "bd_x0 + board_w / 2", "Board centre line (X)"),
    ("bd_y1", "bd_y0 + board_l", "USB end of the board (Y)"),
    ("hold_h", "hold_floor + cam_sq_h + cam_play", "Board holder: height, above the lid, of the faces the shield and the USB sockets rest on"),
    ("pcb_z", "lens_z + hold_h + comp_h", "Z of the camera side of the board"),
    ("pcb_top", "pcb_z + board_t", "Z of the back of the board (the side of the pins)"),
    ("cam_hs", "cam_sq / 2 + 0.2", "Camera pocket: half of its width"),
    ("post_in", "board_w / 2 + 0.45", "Clamp posts: their inner faces, from the board centre line"),
    ("hold_hw", "post_in + clamp_post", "Board holder: half of its width"),
    ("hold_x0", "bd_xc - hold_hw", "Board holder X origin"),
    ("hold_y0", "bd_y0 - ant_l - 1", "Board holder Y origin (1 mm in front of the antenna)"),
    ("hold_len", "ant_l + 1 + board_l + 8.5", "Board holder length"),
    ("stop_in", "usb_pitch / 2 + plug_w / 2 + 0.5", "Back stops: their inner faces, from the board centre line (beside the USB plugs)"),
    ("toe_hw", "board_w / 2 - 3.15", "Clamp: half width of the lip that presses on the board (between the two rows of pins)"),
    ("clamp_z1", "pcb_top + 0.9 + clamp_t", "Z of the top of the clamp"),
    ("pin_ya", "bd_y0 + 2.4", "Locating pin under the shield of the module (Y, on the board centre line)"),
    ("pin_yb", "bd_y1 - usb_l / 2 + 0.45", "Locating pin between the two USB sockets (Y)"),
    ("deck_o", "deck_clr + deck_wall", "Deck outer faces, offset from the hat faces"),
    ("deck_x", "outer_x + 2 * deck_o", "Deck outer size X"),
    ("deck_y", "outer_y + 2 * deck_o", "Deck outer size Y"),
    ("deck_z0", "lens_z - deck_skirt", "Z of the skirt bottom"),
    ("deck_top_z", "lens_z + deck_h", "Z of the underside of the deck top"),
    ("deck_z1", "deck_top_z + deck_top_t", "Z of the deck top surface (the panel lies on it)"),
    ("ctl_x0", "cx - ctl_w / 2", "Panel X origin"),
    ("ctl_y0", "ctl_front", "Panel Y origin"),
    ("ctl_cy", "ctl_front + ctl_d / 2", "Panel centre Y"),
    ("open_x0", "ctl_x0 + ctl_lap", "Panel opening X origin"),
    ("open_y0", "ctl_y0 + ctl_lap", "Panel opening Y origin"),
    ("open_w", "ctl_w - 2 * ctl_lap", "Panel opening width"),
    ("open_d", "ctl_d - 2 * ctl_lap", "Panel opening depth"),
    ("btn_x0", "open_x0 + open_w - btn_edge", "First button centre X (buttons go from right to left)"),
    ("led_x", "btn_x0 - 2.5 * btn_pitch - led_pitch + 4", "LED holes X (between the screen and the third button)"),
    ("enc_x", "btn_x0 - btn_pitch", "Rotary encoder X (in the middle of the place of the three buttons)"),
    ("snd_x", "outer_x - sound_x", "Buzzer / speaker centre X"),
    ("snd_y", "outer_y - sound_y", "Buzzer / speaker centre Y"),
    ("tray_x", "batt_w + 2 * board_clr", "Battery pocket size X"),
    ("tray_y", "batt_l + 2 * board_clr", "Battery pocket size Y"),
    ("tray_x0", "batt_edge + rim_t", "Battery pocket X origin"),
    ("tray_y0", "deck_battery == 1 ? chg_y0 - rim_t - tray_y : outer_y - batt_edge - rim_t - tray_y", "Battery pocket Y origin (in front of the charger board when there is one, else at the back)"),
    ("chg_pw", "chg_board_w + 2 * board_clr", "Charger pocket width"),
    ("chg_x0", "tray_x0", "Charger pocket X origin (behind the battery, in line with its left side)"),
    ("chg_y0", "outer_y - chg_board_l - board_clr", "Charger pocket Y origin (the port end of the board is at the back edge of the lid)"),
    ("chg_x", "chg_x0 + chg_pw / 2", "Charger port: centre of its notch in the back wall of the deck"),
    ("sw_x", "cx + sw_off", "Sled switch: X of the reed pocket, of its wire groove and of the magnet"),
    ("boost_x0", "hold_x0 + boost_dx", "Step-up board: X of its left end"),
    ("relay_x0", "dct_rx + relay_dx", "Relay board: X of its left side"),
    ("usbm_w", "usbc_hole_w + 10", "USB-C mount: width"),
    ("usbm_x0", "usbc_x - usbm_w / 2", "USB-C mount: X origin"),
    ("usbm_y0", "outer_y - 13", "USB-C mount: Y origin (its wall is the back face of the hat)"),
    ("usbz", "lens_z + usbc_z", "Z of the USB-C socket centre"),
    ("bst_pl", "boost_l + 2 * board_clr", "Step-up pocket length"),
    ("bst_pw", "boost_w + 2 * board_clr", "Step-up pocket width"),
    ("rly_pl", "relay_l + 0.5", "Relay pocket length"),
    ("rly_pw", "relay_w + 0.5", "Relay pocket width"),
    ("rly_t", "1.6", "Relay mount: wall thickness"),
    ("rly_z", "lens_z + 1.2 + relay_lift", "Z of the underside of the relay board"),
    ("rly_xc", "relay_x0 + relay_w / 2", "Relay board centre line (X)"),
    ("rly_hy", "relay_y0 + relay_hole_edge", "Y of the two holes of the relay board"),
    ("led_hx", "rly_xc", "LED wires: hole in the lid, X (behind the screw terminal of the relay)"),
    ("led_hy", "outer_y - wall_t - cable_d / 2 - 2", "LED wires: hole in the lid, Y (inside the LED plenum)"),
    ("dct_o", "duct_w + 2 * duct_wall", "Cable duct: outer width"),
    ("dct_lx", "(tray_x0 + tray_x + rim_t + hold_x0) / 2 - dct_o / 2", "Cable duct, left arm: X origin (between the battery tray and the board holder)"),
    ("dct_rx", "hold_x0 + 2 * hold_hw + 1.5", "Cable duct, right arm: X origin (beside the board holder)"),
    ("dct_by", "boost_y0 + bst_pw + boost_gap", "Cable duct, front arm: Y origin (behind the step-up board)"),
    ("dct_ty", "tray_y0 + tray_y + rim_t + 1.5", "Cable duct, back arm: Y origin (behind the battery tray)"),
    ("dct_tx", "chg_x0 + chg_pw + rim_t + 0.5", "Cable duct, back arm: X origin (beside the charger pocket)"),
    ("pcbb_z", "pcb_top + 2.54 + hdr_h", "Z of the underside of the main board (its headers sit on the pin strips of the camera board)"),
    ("pcbt_z", "pcbb_z + pcb_t", "Z of the top of the main board"),
    ("pcb_usbz", "pcbt_z + pcb_pins + 1.2 + 1.6", "Z of the centre of the USB-C socket of the charger module on the main board"),
    ("reed_z0", "floor_t + clr + 1.2", "Bottom of the reed pocket (just above the rebate of the sled floor)"),
    ("mag_y", "panel_t + floor_len - mag_edge - mag_d / 2", "Magnet centre Y (at the back edge of the sled floor)"),
]

ALIASES = {row[0] for row in INPUTS if row[0] != "#"} | {d[0] for d in DERIVED}
PART_NAMES = ["Hood", "Sled", "PlateVial", "PlateRedSea", "PlateColombo", "Diffuser", "Hat", "BoardHolder",
              "TopDeck", "TopPanel", "BatteryTray", "BoardClamp", "UsbMount", "BoostTray", "RelayMount", "CableDuct",
              "PcbSocle"]
PART_FILES = {
    "Hood": "01_hood",
    "Sled": "02_sled",
    "PlateVial": "03_plate_vial_white",
    "PlateRedSea": "04_plate_cal_redsea_white",
    "PlateColombo": "05_plate_cal_colombo_white",
    "Diffuser": "06_diffuser_natural",
    "Hat": "07_hat",
    "BoardHolder": "08_board_holder",
    "TopDeck": "09_top_deck",
    "TopPanel": "10_top_panel",
    "BatteryTray": "11_battery_tray",
    "BoardClamp": "12_board_clamp",
    "UsbMount": "13_usb_c_mount",
    "BoostTray": "14_boost_tray",
    "RelayMount": "15_relay_mount",
    "CableDuct": "16_cable_duct",
    "PcbSocle": "17_pcb_socle",
}
# The camera board and its camera, drawn in place to show how they sit in the
# holder and to check it by script. They are not printed and not exported.
REFERENCE = ["RefBoard", "RefCamera", "RefUsbC", "RefBoost", "RefRelay", "RefPcb"]
# parts printed upside down: their STL is flipped, the STEP stays in assembled orientation
PRINT_FLIPPED = ("Hood", "Hat", "TopDeck", "TopPanel", "BoardClamp")
# parts printed lying on their back face (+Y face on the bed): the USB-C mount,
# so that the hole of its wall is not a bridge
PRINT_ON_BACK = ("UsbMount",)


# alias -> cell address ("B7"). Expressions reference cell addresses on purpose:
# in testing, references through aliases did not trigger the recompute of
# dependent objects after a cell edit, references through addresses do.
CELLS = {}


def X(expr):
    """Replace every spreadsheet alias found in an expression by 'Params.<cell>'."""
    return re.sub(
        r"\b([A-Za-z_]\w*)\b",
        lambda m: "Params." + CELLS[m.group(1)] if m.group(1) in ALIASES else m.group(1),
        str(expr),
    )


def find_cell(sh, alias):
    """Look up the cell carrying an alias in an existing sheet."""
    for i in range(1, 400):
        if sh.getAlias("B%d" % i) == alias:
            return "B%d" % i
    raise KeyError(alias)


# --------------------------------------------------------------------------
# Small builders
# --------------------------------------------------------------------------
class Builder:
    def __init__(self, doc):
        self.doc = doc

    def value(self, alias):
        """Current value of a spreadsheet cell (to decide how many of a feature to draw)."""
        return float(self.doc.getObject("Params").get(alias))

    def box(self, name, L, W, H, x=0, y=0, z=0):
        o = self.doc.addObject("Part::Box", name)
        for prop, e in (("Length", L), ("Width", W), ("Height", H)):
            o.setExpression(prop, X(e))
        for ax, e in (("x", x), ("y", y), ("z", z)):
            o.setExpression("Placement.Base." + ax, X(e))
        return o

    def cyl(self, name, r, h, x=0, y=0, z=0, axis="z"):
        o = self.doc.addObject("Part::Cylinder", name)
        if axis == "x":      # local Z -> +X
            o.Placement = App.Placement(App.Vector(), App.Rotation(App.Vector(0, 1, 0), 90))
        elif axis == "y":    # local Z -> +Y
            o.Placement = App.Placement(App.Vector(), App.Rotation(App.Vector(1, 0, 0), -90))
        o.setExpression("Radius", X(r))
        o.setExpression("Height", X(h))
        for a, e in (("x", x), ("y", y), ("z", z)):
            o.setExpression("Placement.Base." + a, X(e))
        return o

    def fuse(self, name, shapes):
        o = self.doc.addObject("Part::MultiFuse", name)
        o.Shapes = list(shapes)
        o.Refine = True
        return o

    def cut(self, name, base, tools):
        tools = list(tools)
        tool = tools[0] if len(tools) == 1 else self.fuse(name + "_tools", tools)
        o = self.doc.addObject("Part::Cut", name)
        o.Base = base
        o.Tool = tool
        o.Refine = True
        return o

    def ring(self, name, outer_off, inner_off, h, z, zpad=1.0):
        """Rectangular ring following the outer footprint, offsets measured inward."""
        o = self.box(
            name + "_o", "outer_x - 2 * (%s)" % outer_off, "outer_y - 2 * (%s)" % outer_off,
            h, outer_off, outer_off, z)
        i = self.box(
            name + "_i", "outer_x - 2 * (%s)" % inner_off, "outer_y - 2 * (%s)" % inner_off,
            "(%s) + 4" % h, inner_off, inner_off, "(%s) - 2" % z)
        return self.cut(name, o, [i])


# Kit name engraved in the card pocket of each calibration plate, with a
# pictogram above it: the original drawings of cad/pictograms/*.json, or an
# outline file of your own (a 2D drawing exported as STL, kept out of the
# repository: cad/logos/<key>.stl or CHAMBER_LOGO_<KEY>=path).
KIT_ENGRAVING = {
    "PlateRedSea": ("RED SEA", "redsea", "seahorse"),
    "PlateColombo": ("COLOMBO", "colombo", "fish"),
}
FONT = os.path.join(os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else os.getcwd(),
                    "fonts", "DejaVuSans-Bold.ttf")


def text_solid(text, height, depth):
    """Extruded text, centred on the origin, from z = 0 to depth."""
    chars = Part.makeWireString(text, FONT, height, 0)
    faces = []
    for wires in chars:
        if wires:
            faces.append(Part.Face(wires, "Part::FaceMakerBullseye"))
    shape = Part.makeCompound(faces)
    bb = shape.BoundBox
    shape.translate(App.Vector(-bb.Center.x, -bb.Center.y, 0))
    return shape.extrude(App.Vector(0, 0, depth))


def pictogram_faces(path):
    """Faces of a pictogram: JSON with polygons (outer ring + holes)."""
    import json

    data = json.load(open(path, encoding="utf-8"))
    faces = []
    for poly in data["polygons"]:
        wires = [Part.makePolygon([App.Vector(x, y, 0) for x, y in ring])
                 for ring in [poly["outer"]] + poly.get("holes", [])]
        faces.append(Part.Face(wires, "Part::FaceMakerBullseye"))
    return Part.makeCompound(faces)


def outline_solid(path, max_w, max_h, depth):
    """Engraving from a 2D outline given as an STL (flat drawing or relief seen
    from above): the triangles are projected on XY, merged into faces, scaled to
    fit max_w x max_h, centred on the origin and extruded from z = 0 to depth."""
    if path.lower().endswith(".json"):
        merged = pictogram_faces(path)
    else:
        import Mesh

        mesh = Mesh.Mesh(path)
        tris = []
        for facet in mesh.Facets:
            pts = [App.Vector(p[0], p[1], 0) for p in facet.Points]
            area2 = (pts[1] - pts[0]).cross(pts[2] - pts[0]).Length
            if area2 > 1e-9:
                tris.append(Part.Face(Part.makePolygon(pts + [pts[0]])))
        if not tris:
            raise RuntimeError("no usable triangle in " + path)
        merged = tris[0].multiFuse(tris[1:]).removeSplitter()
    bb = merged.BoundBox
    k = min(max_w / bb.XLength, max_h / bb.YLength)
    merged.translate(App.Vector(-bb.Center.x, -bb.Center.y, 0))
    merged.scale(k)
    return Part.makeCompound(merged.Faces).extrude(App.Vector(0, 0, depth))


def logo_path(key, pictogram):
    """Your own outline file if there is one, else the bundled pictogram."""
    env = os.environ.get("CHAMBER_LOGO_" + key.upper())
    if env and os.path.isfile(env):
        return env
    here = os.path.dirname(FONT).rsplit(os.sep, 1)[0]
    candidate = os.path.join(here, "logos", key + ".stl")
    if os.path.isfile(candidate):
        return candidate
    candidate = os.path.join(here, "pictograms", pictogram + ".json")
    return candidate if os.path.isfile(candidate) else None


def make_sheet(doc, overrides=None):
    """The Params spreadsheet: inputs (with the overrides applied) and derived values."""
    overrides = overrides or {}
    # ---- spreadsheet ----------------------------------------------------
    sh = doc.addObject("Spreadsheet::Sheet", "Params")
    sh.set("A1", "Parameter")
    sh.set("B1", "Value")
    sh.set("C1", "Comment (blue = input, grey = derived formula)")
    row = 2
    cells = CELLS
    cells.clear()
    for item in INPUTS:
        if item[0] == "#":
            sh.set("A%d" % row, item[1])
            row += 1
            continue
        alias, value, comment = item
        sh.set("A%d" % row, alias)
        sh.set("B%d" % row, repr(float(overrides.get(alias, value))))
        sh.setAlias("B%d" % row, alias)
        sh.set("C%d" % row, comment)
        cells[alias] = "B%d" % row
        row += 1
    row += 1
    sh.set("A%d" % row, "Derived values (do not edit)")
    row += 1
    for alias, formula, comment in DERIVED:
        sh.set("A%d" % row, alias)
        sh.setAlias("B%d" % row, alias)
        sh.set("B%d" % row, "=" + formula)
        sh.set("C%d" % row, comment)
        cells[alias] = "B%d" % row
        row += 1
    try:
        derived_names = {d[0] for d in DERIVED}
        for alias, cell in cells.items():
            colour = (0.85, 0.85, 0.85, 1.0) if alias in derived_names else (0.75, 0.88, 1.0, 1.0)
            sh.setBackground(cell, colour)
    except Exception:
        pass  # cosmetics only
    doc.recompute()
    return sh


def power_on(overrides):
    """What goes on the lid for the power: 0 nothing (the charger board's own port), 1 the
    modules, 2 the main board of pcb/. Only with the battery (deck_battery = 1)."""
    if option(overrides, "deck_battery") != 1:
        return 0
    return option(overrides, "deck_power")


def usbc_panel_on(overrides):
    """A USB-C panel socket in a mount of its own: with the modules when usbc_panel = 1;
    else the socket of the charger module is the port (on the lid, or on the main board)."""
    return power_on(overrides) == 1 and option(overrides, "usbc_panel") == 1


def option(overrides, name):
    """Value of an OPTION parameter: decides which features are built."""
    for item in INPUTS:
        if item[0] == name:
            return int(round(float((overrides or {}).get(name, item[1]))))
    raise KeyError(name)


SCREENS = {1: "oled096", 2: "oled091", 3: "oled130"}


def build_panel(b, overrides=None):
    """Control panel: a plate on the deck top with the window of the screen
    (and a frame that locates its board underneath), the holes of the buttons
    and of the LEDs. Printed upside down: the visible face on the bed."""
    screen = option(overrides, "deck_screen")
    buttons = max(0, min(3, option(overrides, "deck_buttons")))
    round_buttons = option(overrides, "deck_button_type") == 2
    knob = option(overrides, "deck_button_type") == 3
    leds = option(overrides, "deck_leds")

    plate = b.box("Panel_plate", "ctl_w", "ctl_d", "ctl_t", "ctl_x0", "ctl_y0", "deck_z1")
    solids = [plate]
    cuts = []
    for i, (sx, sy) in enumerate(PANEL_SCREWS):
        cuts.append(b.cyl("Panel_screw%d" % i, "screw_clear_d / 2", "ctl_t + 2", sx, sy, "deck_z1 - 1"))

    if power_on(overrides) == 2:
        # the screen, the knob and the LED are on the main board: nothing is fixed on the
        # panel, it is a plain plate with a window and two holes right above them
        cuts.append(b.box("Panel_window", "oled096_win_w + 2 * pcb_win_play", "oled096_win_h + 2 * pcb_win_play", "ctl_t + 2",
                          "pcb_oled_x - oled096_win_w / 2 - pcb_win_play",
                          "pcb_ctl_y + oled096_win_d - oled096_win_h / 2 - pcb_win_play", "deck_z1 - 1"))
        cuts.append(b.box("Panel_window_step", "oled096_win_w + 2 * (pcb_win_play + pcb_win_step)",
                          "oled096_win_h + 2 * (pcb_win_play + pcb_win_step)", "ctl_t", "pcb_oled_x - oled096_win_w / 2 - pcb_win_play - pcb_win_step",
                          "pcb_ctl_y + oled096_win_d - oled096_win_h / 2 - pcb_win_play - pcb_win_step", "deck_z1 + ctl_t / 2"))
        cuts.append(b.cyl("Panel_knob", "pcb_knob_hole / 2", "ctl_t + 2", "pcb_knob_x", "pcb_ctl_y", "deck_z1 - 1"))
        if leds:
            cuts.append(b.cyl("Panel_led0", "led_d / 2", "ctl_t + 2", "pcb_rgb_x", "pcb_ctl_y", "deck_z1 - 1"))
        return b.cut("TopPanel", plate, cuts)

    screwed = screen == 1 and b.value("oled096_hole_px") > 0
    if screwed:
        # 0.96 in module screwed on four posts by its holes (M2 x 4 self-tapping): the posts
        # are as high as the glass, so the glass touches the panel; pins on the far (+Y) edge
        pre = "oled096"
        wx = "open_x0 + 3 + scr_rim_t + scr_clr + oled096_pcb_w / 2"
        for i, (sx, sy) in enumerate(((-1, -1), (1, -1), (-1, 1), (1, 1))):
            hx, hy = "(%s) + %d * oled096_hole_px / 2" % (wx, sx), "ctl_cy + %d * oled096_hole_py / 2" % sy
            solids.append(b.cyl("Panel_screen_post%d" % i, "scr_post_d / 2", "scr_glass_t + 0.01", hx, hy,
                                "deck_z1 - scr_glass_t"))
            cuts.append(b.cyl("Panel_screen_pilot%d" % i, "scr_pilot_d / 2", "scr_glass_t + ctl_t - 0.8", hx, hy,
                              "deck_z1 - scr_glass_t - 0.01"))
        cuts.append(b.box("Panel_window", pre + "_win_w", pre + "_win_h", "ctl_t + 2",
                          "(%s) - %s_win_w / 2" % (wx, pre), "ctl_cy + %s_win_d - %s_win_h / 2" % (pre, pre), "deck_z1 - 1"))
    elif screen in SCREENS:
        pre = SCREENS[screen]
        w, h = pre + "_pcb_w + 2 * scr_clr", pre + "_pcb_h + 2 * scr_clr"
        x0, y0 = "open_x0 + 3 + scr_rim_t", "ctl_cy - (%s) / 2" % h
        # frame around the board, open on the side of the pins
        rim_o = b.box("Panel_screen_rim_o", "(%s) + 2 * scr_rim_t" % w, "(%s) + 2 * scr_rim_t" % h, "scr_rim_h",
                      "(%s) - scr_rim_t" % x0, "(%s) - scr_rim_t" % y0, "deck_z1 - scr_rim_h")
        rim_i = b.box("Panel_screen_rim_i", w, h, "scr_rim_h + 2", x0, y0, "deck_z1 - scr_rim_h - 1")
        if screen == 2:   # 0.91 in: pins at the left end, lit area shifted to the right
            gap = b.box("Panel_screen_pins", "scr_rim_t + 2", h, "scr_rim_h + 2", "(%s) - scr_rim_t - 1" % x0, y0, "deck_z1 - scr_rim_h - 1")
            wx, wy = "(%s) + (%s) / 2 + %s_win_d" % (x0, w, pre), "ctl_cy"
        else:             # pins on the far (+Y) edge, lit area shifted towards them
            gap = b.box("Panel_screen_pins", w, "scr_rim_t + 2", "scr_rim_h + 2", x0, "(%s) + (%s) - 1" % (y0, h), "deck_z1 - scr_rim_h - 1")
            wx, wy = "(%s) + (%s) / 2" % (x0, w), "ctl_cy + %s_win_d" % pre
        solids.append(b.cut("Panel_screen_frame", rim_o, [rim_i, gap]))
        cuts.append(b.box("Panel_window", pre + "_win_w", pre + "_win_h", "ctl_t + 2",
                          "(%s) - %s_win_w / 2" % (wx, pre), "(%s) - %s_win_h / 2" % (wy, pre), "deck_z1 - 1"))

    if knob:
        # rotary encoder: its bushing through the panel, its nut on top; a ring under the
        # panel takes its anti-rotation lug whatever the way it is turned
        buttons = 0
        cuts.append(b.cyl("Panel_knob", "enc_d / 2", "ctl_t + 2", "enc_x", "ctl_cy", "deck_z1 - 1"))
        if b.value("enc_lug_depth") > 0:
            ring_o = b.cyl("Panel_knob_lug_o", "enc_lug_r + 1.3", "enc_lug_depth + 1", "enc_x", "ctl_cy", "deck_z1 - 1")
            ring_i = b.cyl("Panel_knob_lug_i", "enc_lug_r - 1.3", "enc_lug_depth + 3", "enc_x", "ctl_cy", "deck_z1 - 2")
            cuts.append(b.cut("Panel_knob_lug", ring_o, [ring_i]))
    for i in range(buttons):
        bx = "btn_x0 - %d * btn_pitch" % i
        if round_buttons:
            cuts.append(b.cyl("Panel_button%d" % i, "rbtn_d / 2", "ctl_t + 2", bx, "ctl_cy", "deck_z1 - 1"))
        else:
            cuts.append(b.box("Panel_button%d" % i, "mx_cut", "mx_cut", "ctl_t + 2",
                              "(%s) - mx_cut / 2" % bx, "ctl_cy - mx_cut / 2", "deck_z1 - 1"))
            # the clips of the switch need a thin plate: the panel is thinned from underneath
            cuts.append(b.box("Panel_button%d_relief" % i, "mx_cut + 3", "mx_cut + 3", "ctl_t - mx_plate_t + 1",
                              "(%s) - mx_cut / 2 - 1.5" % bx, "ctl_cy - mx_cut / 2 - 1.5", "deck_z1 - 1"))

    for i, k in enumerate({1: [1], 3: [-1, 0, 1]}.get(leds, [])):
        cuts.append(b.cyl("Panel_led%d" % i, "led_d / 2", "ctl_t + 2", "led_x", "ctl_cy + %d * led_pitch" % k, "deck_z1 - 1"))

    base = b.fuse("Panel_solid", solids) if len(solids) > 1 else plate
    return b.cut("TopPanel", base, cuts)


# Panel screws: in the middle of the overlap, at the four corners
PANEL_SCREWS = [("ctl_x0 + ctl_lap / 2", "ctl_y0 + ctl_lap / 2"),
                ("ctl_x0 + ctl_w - ctl_lap / 2", "ctl_y0 + ctl_lap / 2"),
                ("ctl_x0 + ctl_lap / 2", "ctl_y0 + ctl_d - ctl_lap / 2"),
                ("ctl_x0 + ctl_w - ctl_lap / 2", "ctl_y0 + ctl_d - ctl_lap / 2")]


def build_deck(b, overrides=None):
    """Top deck: a cover that sits on the lid, a skirt around the hat keeps it
    in place. Printed upside down (top on the bed): walls, bosses and the
    buzzer ring grow upwards, every notch is open towards the top of the print."""
    sound = option(overrides, "deck_sound")
    battery = option(overrides, "deck_battery")
    parts = {}

    outer = b.box("Deck_outer", "deck_x", "deck_y", "deck_z1 - deck_z0", "-deck_o", "-deck_o", "deck_z0")
    room = b.box("Deck_room", "outer_x + 2 * deck_clr", "outer_y + 2 * deck_clr", "deck_top_z - deck_z0 + 1",
                 "-deck_clr", "-deck_clr", "deck_z0 - 1")
    shell = b.cut("Deck_shell", outer, [room])
    # four corner blocks stand on the lid: they carry the deck
    rest = "deck_rest + deck_clr"
    blocks = [b.box("Deck_rest%d" % i, rest, rest, "deck_h + 0.5", x, y, "lens_z")
              for i, (x, y) in enumerate((("-deck_clr", "-deck_clr"), ("outer_x - deck_rest", "-deck_clr"),
                                          ("-deck_clr", "outer_y - deck_rest"), ("outer_x - deck_rest", "outer_y - deck_rest")))]
    solids = [shell] + blocks
    for i, (sx, sy) in enumerate(PANEL_SCREWS):
        solids.append(b.cyl("Deck_boss%d" % i, "3.5", "boss_h + 0.5", sx, sy, "deck_top_z - boss_h"))
    cuts = [b.box("Deck_panel_opening", "open_w", "open_d", "deck_top_t + boss_h + 2", "open_x0", "open_y0", "deck_top_z - boss_h - 1")]
    for i, (sx, sy) in enumerate(PANEL_SCREWS):
        cuts.append(b.cyl("Deck_pilot%d" % i, "screw_pilot_d / 2", "deck_top_t + boss_h + 2", sx, sy, "deck_top_z - boss_h - 1"))
    # USB cable of the board and wires of the light, through the back wall and its skirt
    cuts.append(b.box("Deck_usb_notch", "usb_notch + 2", "deck_o + 2", "deck_skirt + 13",
                      "bd_xc - usb_notch / 2 - 1", "outer_y - 1", "deck_z0 - 1"))
    if sound == 1 and power_on(overrides) == 2:
        # the buzzer is soldered on the main board: no ring, a cluster of holes above it
        cuts.append(b.cyl("Deck_sound0", "sound_hole_d / 2", "deck_top_t + 2", "pcb_bz_x", "pcb_bz_y", "deck_top_z - 1"))
        for i in range(4):
            dx, dy = math.cos(math.radians(45 + 90 * i)), math.sin(math.radians(45 + 90 * i))
            cuts.append(b.cyl("Deck_sound%d" % (i + 1), "sound_hole_d / 2", "deck_top_t + 2",
                              "pcb_bz_x + 3.2 * %.4f" % dx, "pcb_bz_y + 3.2 * %.4f" % dy, "deck_top_z - 1"))
    elif sound == 1:
        ring_o = b.cyl("Deck_buzzer_o", "buzzer_d / 2 + 1.6", "buzzer_h + 0.5", "snd_x", "snd_y", "deck_top_z - buzzer_h")
        ring_i = b.cyl("Deck_buzzer_i", "buzzer_d / 2", "buzzer_h + 1", "snd_x", "snd_y", "deck_top_z - buzzer_h - 1")
        solids.append(b.cut("Deck_buzzer_ring", ring_o, [ring_i]))
        cuts.append(b.cyl("Deck_sound0", "sound_hole_d / 2", "deck_top_t + 2", "snd_x", "snd_y", "deck_top_z - 1"))
    elif sound == 2:
        ring_o = b.cyl("Deck_speaker_o", "speaker_d / 2 + 1.6", "4.5", "snd_x", "snd_y", "deck_top_z - 4")
        ring_i = b.cyl("Deck_speaker_i", "speaker_d / 2", "5", "snd_x", "snd_y", "deck_top_z - 5")
        solids.append(b.cut("Deck_speaker_ring", ring_o, [ring_i]))
        cuts.append(b.cyl("Deck_sound0", "sound_hole_d / 2", "deck_top_t + 2", "snd_x", "snd_y", "deck_top_z - 1"))
        for i in range(6):
            dx, dy = math.cos(math.radians(60 * i)), math.sin(math.radians(60 * i))
            cuts.append(b.cyl("Deck_sound%d" % (i + 1), "sound_hole_d / 2", "deck_top_t + 2",
                              "snd_x + speaker_d / 4 * %.4f" % dx, "snd_y + speaker_d / 4 * %.4f" % dy, "deck_top_z - 1"))
    if battery:
        # the battery lies on the lid in a small rim
        tray_o = b.box("Tray_o", "tray_x + 2 * rim_t", "tray_y + 2 * rim_t", "rim_h", "tray_x0 - rim_t", "tray_y0 - rim_t", "lens_z")
        tray_i = b.box("Tray_i", "tray_x", "tray_y", "rim_h + 2", "tray_x0", "tray_y0", "lens_z - 1")
        solid = [tray_o]
        tray_cuts = [tray_i]
        mode = power_on(overrides)
        if battery == 1 and usbc_panel_on(overrides):
            # USB-C panel socket: its flange sits in a notch of the back wall, open at the bottom
            # so that the deck can be lifted off with the socket in place
            cuts.append(b.box("Deck_usbc_notch", "usbc_flange_w + 1", "deck_o + 2",
                              "usbz + usbc_flange_h / 2 + 0.5 - deck_z0 + 1",
                              "usbc_x - usbc_flange_w / 2 - 0.5", "outer_y - 1", "deck_z0 - 1"))
        elif mode == 2:
            # the charger is on the main board: a notch open at the bottom, so that the deck can
            # be lifted off; the wall of the socle fills it below the socket
            cuts.append(b.box("Deck_pcb_usb_notch", "pcb_chg_w", "deck_o + 2", "pcb_usbz + 3.75 - deck_z0 + 1",
                              "pcb_chg_x - pcb_chg_w / 2", "outer_y - 1", "deck_z0 - 1"))
            for k, x in enumerate(("pcb_cled_x0", "pcb_cled_x1")):
                cuts.append(b.cyl("Deck_charge_led%d" % k, "1.7", "deck_top_t + 2", x, "pcb_cled_y", "deck_top_z - 1"))
        elif battery == 1:
            # charger port: a notch in the back wall, in front of the USB-C socket of the charger board
            cuts.append(b.box("Deck_charger_notch", "chg_w", "deck_o + 2", "chg_h + deck_skirt + 1",
                              "chg_x - chg_w / 2", "outer_y - 1", "deck_z0 - 1"))
        if battery == 1 and mode != 2:
            # pocket of the charger board, behind the battery (the camera board and its USB plugs
            # take the place beside it): the back wall of the tray is its front stop, two walls
            # carry on to the back edge of the lid
            solid += [
                b.box("Chg_left", "rim_t", "outer_y - chg_y0 + 0.5", "rim_h", "chg_x0 - rim_t", "chg_y0 - 0.5", "lens_z"),
                b.box("Chg_right", "rim_t", "outer_y - chg_y0 + 0.5", "rim_h", "chg_x0 + chg_pw", "chg_y0 - 0.5", "lens_z"),
            ]
            # wires of the battery: through the wall between the two pockets
            tray_cuts.append(b.box("Tray_wires", "10", "rim_t + 2", "rim_h + 1", "chg_x - 5", "chg_y0 - rim_t - 1", "lens_z"))
            # wires to the board: over the right wall of the charger pocket, lowered at its front end
            tray_cuts.append(b.box("Chg_wires", "rim_t + 2", "8", "rim_h", "chg_x0 + chg_pw - 1", "chg_y0 + 1",
                                   "lens_z + rim_h / 2"))
            if usbc_panel_on(overrides):
                # wires of the USB-C panel socket to the input of the charger board, near its back end
                tray_cuts.append(b.box("Chg_usb_wires", "rim_t + 2", "6", "rim_h", "chg_x0 + chg_pw - 1",
                                       "outer_y - 9", "lens_z + rim_h / 2"))
        elif battery == 1:
            # the charger is on the main board: the wires of the battery leave the tray at its
            # back left corner and go up in front of the left edge of the board, to its connector
            tray_cuts.append(b.box("Tray_wires", "10", "rim_t + 2", "rim_h + 1", "tray_x0 + 1",
                                   "tray_y0 + tray_y - 1", "lens_z"))
        if battery == 2:
            tray_cuts.append(b.box("Tray_wires", "rim_t + 2", "10", "rim_h + 1", "tray_x0 + tray_x - 1",
                                   "tray_y0 + tray_y - 14", "lens_z"))
        base = solid[0] if len(solid) == 1 else b.fuse("Tray_solid", solid)
        parts["BatteryTray"] = b.cut("BatteryTray", base, tray_cuts)
    parts["TopDeck"] = b.cut("TopDeck", b.fuse("Deck_solid", solids), cuts)
    return parts


def build_power(b, mode, panel=True, relay_holes=4):
    """What carries the power, glued on the lid. The mount of the USB-C panel socket (in
    the back face) when there is one (panel). With deck_power = 1: a pocket for the step-up board,
    the mount of the relay board and one cable duct that links them; with
    deck_power = 2: the socle of the main board of pcb/. The modules or the board
    are drawn too, for reference."""
    z0 = "lens_z"
    parts = {}

    def group(name, shapes):
        o = b.doc.addObject("Part::Compound", name)
        o.Links = shapes
        return o

    if panel:
        # ---- USB-C panel socket: an upright wall, flush with the back face of the hat,
        #      the socket snaps into its hole, its flange sits in a notch of the deck
        wall_h = "usbc_z + usbc_flange_h / 2 + 1.5"
        solids = [
            b.box("Usbm_base", "usbm_w", "13", "1.2", "usbm_x0", "usbm_y0", z0),
            b.box("Usbm_wall", "usbm_w", "usbc_panel_t", wall_h, "usbm_x0", "outer_y - usbc_panel_t", z0),
            b.box("Usbm_gusset0", "1.6", "13", "usbc_z", "usbm_x0", "usbm_y0", z0),
            b.box("Usbm_gusset1", "1.6", "13", "usbc_z", "usbm_x0 + usbm_w - 1.6", "usbm_y0", z0),
        ]
        hole = b.box("Usbm_hole", "usbc_hole_w", "usbc_panel_t + 2", "usbc_hole_h",
                     "usbc_x - usbc_hole_w / 2", "outer_y - usbc_panel_t - 1", "usbz - usbc_hole_h / 2")
        parts["UsbMount"] = b.cut("UsbMount", b.fuse("Usbm_solid", solids), [hole])
        group("RefUsbC", [
            b.box("Ref_usbc_flange", "usbc_flange_w", "1.8", "usbc_flange_h", "usbc_x - usbc_flange_w / 2", "outer_y",
                  "usbz - usbc_flange_h / 2"),
            b.box("Ref_usbc_body", "usbc_hole_w - 0.4", "12", "usbc_hole_h - 0.4", "usbc_x - usbc_hole_w / 2 + 0.2",
                  "outer_y - 12", "usbz - usbc_hole_h / 2 + 0.2"),
        ])
    if mode == 2:
        parts["PcbSocle"] = build_pcb_socle(b, group)
        return parts

    # ---- step-up board: a rim, open at both ends for its wires
    o = b.box("Bst_o", "bst_pl + 3.2", "bst_pw + 3.2", "3", "boost_x0 - board_clr - 1.6", "boost_y0 - board_clr - 1.6", z0)
    i = b.box("Bst_i", "bst_pl", "bst_pw", "5", "boost_x0 - board_clr", "boost_y0 - board_clr", "lens_z - 1")
    ends = b.box("Bst_ends", "bst_pl + 6", "bst_pw - 5", "4", "boost_x0 - board_clr - 3", "boost_y0 - board_clr + 2.5",
                 "lens_z + 1")
    parts["BoostTray"] = b.cut("BoostTray", o, [i, ends])

    if relay_holes == 2:
        # ---- relay board: a tray with two posts and their pegs in the holes of the board,
        #      a shoulder along each side, open at the back for the wires of the screw terminal
        rx0, ry0 = "relay_x0 - 0.25", "relay_y0 - 0.25"
        top = "1.2 + relay_lift + 1.6 + 1.2"
        o = b.box("Rly_o", "rly_pw + 2 * rly_t", "rly_pl + 2 * rly_t", top, "%s - rly_t" % rx0, "%s - rly_t" % ry0, z0)
        i = b.box("Rly_i", "rly_pw", "rly_pl", top, rx0, ry0, "lens_z + 1.2")
        back = b.box("Rly_back", "rly_pw + 2 * rly_t + 2", "rly_t + 2", top, "%s - rly_t - 1" % rx0, "%s + rly_pl - 1" % ry0,
                     "rly_z - 0.6")
        tray = b.cut("Rly_tray", o, [i, back])
        solids = [tray,
                  b.box("Rly_shoulder0", "0.8", "rly_pl", "relay_lift", rx0, ry0, "lens_z + 1.2"),
                  b.box("Rly_shoulder1", "0.8", "rly_pl", "relay_lift", "%s + rly_pw - 0.8" % rx0, ry0, "lens_z + 1.2")]
        for k, sx in enumerate((-1, 1)):
            x = "rly_xc + %d * relay_hole_pitch / 2" % sx
            solids.append(b.cyl("Rly_post%d" % k, "1.9", "relay_lift + 0.01", x, "rly_hy", "lens_z + 1.19"))
            solids.append(b.cyl("Rly_peg%d" % k, "relay_hole_d / 2 - 0.15", "2.4", x, "rly_hy", "rly_z"))
        parts["RelayMount"] = b.fuse("RelayMount", solids)
    else:
        # ---- relay board with a hole in each corner: a flat frame under its outline, a post
        #      under each hole and a peg in it; nothing around the board, so the pins of the
        #      control end and the screw terminal stay free
        rx0, ry0 = "relay_x0 - 0.25", "relay_y0 - 0.25"
        o = b.box("Rly_o", "rly_pw + 2 * rly_t", "rly_pl + 2 * rly_t", "1.2", "%s - rly_t" % rx0, "%s - rly_t" % ry0, z0)
        i = b.box("Rly_i", "rly_pw - 2 * relay_hole_edge - 3", "rly_pl - 2 * relay_hole_edge - 3", "3",
                  "%s + relay_hole_edge + 1.5" % rx0, "%s + relay_hole_edge + 1.5" % ry0, "lens_z - 1")
        solids = [b.cut("Rly_frame", o, [i])]
        for k, (hx, hy) in enumerate(RELAY4_HOLES):
            solids.append(b.cyl("Rly_post%d" % k, "relay_hole_d / 2 + 1.4", "relay_lift + 0.01", hx, hy, "lens_z + 1.19"))
            solids.append(b.cyl("Rly_peg%d" % k, "relay_hole_d / 2 - 0.15", "2.4", hx, hy, "rly_z"))
        parts["RelayMount"] = b.fuse("RelayMount", solids)

    # ---- cable duct: an open channel along the battery tray, in front of the camera
    #      board and up to the relay, with an arm behind the battery to the charger board.
    #      Tabs along the top of its walls keep the wires in; the wires leave it over a wall.
    w, ci = "duct_wall", "duct_w"
    arms = [  # name, x0, y0, x1, y1 of the outer outline
        ("left", "dct_lx", "dct_by", "dct_lx + dct_o", "dct_ty + dct_o"),
        ("front", "dct_lx", "dct_by", "dct_rx + dct_o", "dct_by + dct_o"),
        ("right", "dct_rx", "dct_by", "dct_rx + dct_o", "relay_y0 - 2.5"),
        ("back", "dct_tx", "dct_ty", "dct_lx + dct_o", "dct_ty + dct_o"),
    ]
    outer, inner = [], []
    for name, x0, y0, x1, y1 in arms:
        outer.append(b.box("Dct_%s_o" % name, "(%s) - (%s)" % (x1, x0), "(%s) - (%s)" % (y1, y0), "duct_h", x0, y0, z0))
    # channels: the right arm is open towards the relay, the back arm towards the charger board
    inner += [
        b.box("Dct_left_i", ci, "dct_ty + %s + %s - dct_by - %s" % (w, ci, w), "duct_h", "dct_lx + %s" % w, "dct_by + %s" % w,
              "lens_z + %s" % w),
        b.box("Dct_front_i", "dct_rx + %s + %s - dct_lx - %s" % (w, ci, w), ci, "duct_h", "dct_lx + %s" % w, "dct_by + %s" % w,
              "lens_z + %s" % w),
        b.box("Dct_right_i", ci, "relay_y0 - dct_by", "duct_h", "dct_rx + %s" % w, "dct_by + %s" % w, "lens_z + %s" % w),
        b.box("Dct_back_i", "dct_lx + %s + %s - dct_tx + 1" % (w, ci), ci, "duct_h", "dct_tx - 1", "dct_ty + %s" % w,
              "lens_z + %s" % w),
        # the wires of the step-up board come in through the front wall, at both ends of the board
        b.box("Dct_bst_in", "6", "%s + 1" % w, "duct_h", "boost_x0 + 0.5", "dct_by - 0.5", "lens_z + %s" % w),
        b.box("Dct_bst_out", "6", "%s + 1" % w, "duct_h", "boost_x0 + boost_l - 6.5", "dct_by - 0.5", "lens_z + %s" % w),
    ]
    duct = b.cut("Dct_channel", b.fuse("Dct_solid", outer), inner)
    # retaining tabs, every 15 mm on alternate walls of each straight run
    tabs = []
    tz = "lens_z + duct_h - 1"

    def tab(name, x, y, along_x):
        if along_x:
            return b.box(name, "3", "duct_lip + 0.01", "1", x, y, tz)
        return b.box(name, "duct_lip + 0.01", "3", "1", x, y, tz)

    def run(name, start, length, fixed_lo, fixed_hi, along_x, step=15.0):
        n = int(length // step)
        for k in range(n):
            pos = "(%s) + %.1f" % (start, 6 + k * step)
            if k % 2 == 0:
                where = "(%s) - 0.005" % fixed_lo
            else:
                where = "(%s) - duct_lip + 0.005" % fixed_hi
            if along_x:
                tabs.append(tab("Dct_tab_%s%d" % (name, k), pos, where, True))
            else:
                tabs.append(tab("Dct_tab_%s%d" % (name, k), where, pos, False))

    g = b.value
    run("l", "dct_by + dct_o", g("dct_ty") - g("dct_by") - g("dct_o") - 3, "dct_lx + %s" % w, "dct_lx + %s + %s" % (w, ci), False)
    run("r", "dct_by + dct_o", g("relay_y0") - 2.5 - g("dct_by") - g("dct_o") - 3, "dct_rx + %s" % w,
        "dct_rx + %s + %s" % (w, ci), False)
    run("f", "dct_lx + dct_o + 8", g("dct_rx") - g("dct_lx") - g("dct_o") - 20, "dct_by + %s" % w,
        "dct_by + %s + %s" % (w, ci), True)
    parts["CableDuct"] = b.fuse("CableDuct", [duct] + tabs) if tabs else duct

    # ---- the modules, drawn for reference (not printed)
    group("RefBoost", [
        b.box("Ref_bst_pcb", "boost_l", "boost_w", "1.6", "boost_x0", "boost_y0", z0),
        b.box("Ref_bst_parts", "boost_l - 8", "boost_w - 3", "5.5", "boost_x0 + 4", "boost_y0 + 1.5", "lens_z + 1.6"),
    ])
    pcb = b.box("Ref_rly_pcb_o", "relay_w", "relay_l", "1.6", "relay_x0", "relay_y0", "rly_z")
    if relay_holes == 2:
        holes = [b.cyl("Ref_rly_hole%d" % k, "relay_hole_d / 2", "3.6", "rly_xc + %d * relay_hole_pitch / 2" % sx, "rly_hy",
                       "rly_z - 1") for k, sx in enumerate((-1, 1))]
    else:
        holes = [b.cyl("Ref_rly_hole%d" % k, "relay_hole_d / 2", "3.6", hx, hy, "rly_z - 1")
                 for k, (hx, hy) in enumerate(RELAY4_HOLES)]
    group("RefRelay", [
        b.cut("Ref_rly_pcb", pcb, holes),
        b.box("Ref_rly_body", "relay_w - 0.6", "19.5", "relay_h - 1.6", "relay_x0 + 0.3", "relay_y0 + 8", "rly_z + 1.6"),
        # (between the holes of the corners on a board with four)
        b.box("Ref_rly_terminal", "relay_w - 1.2" if relay_holes == 2 else "relay_w - 2 * relay_hole_edge - relay_hole_d - 1",
              "7.4", "10", "relay_x0 + 0.6" if relay_holes == 2 else "relay_x0 + relay_hole_edge + relay_hole_d / 2 + 0.5",
              "relay_y0 + relay_l - 7.6", "rly_z + 1.6"),
        b.box("Ref_rly_pins", "7.62", "2.54", "8.5", "rly_xc - 3.81", "relay_y0 + 1.0", "rly_z + 1.6"),
    ])
    return parts


# The four holes of a relay board with a hole in each corner (relay_holes = 4)
RELAY4_HOLES = [("relay_x0 + relay_hole_edge", "relay_y0 + relay_hole_edge"),
                ("relay_x0 + relay_w - relay_hole_edge", "relay_y0 + relay_hole_edge"),
                ("relay_x0 + relay_hole_edge", "relay_y0 + relay_l - relay_hole_edge"),
                ("relay_x0 + relay_w - relay_hole_edge", "relay_y0 + relay_l - relay_hole_edge")]


PCB_HOLES = [("pcb_hx0", "pcb_hy0"), ("pcb_hx1", "pcb_hy0"), ("pcb_hx0", "pcb_hy1"), ("pcb_hx1", "pcb_hy1"),
             ("pcb_fx0", "pcb_fy"), ("pcb_fx1", "pcb_fy")]


def build_pcb_socle(b, group):
    """Socle of the main board: six posts under its holes (M3 self-tapping screws),
    joined by low rails around the board holder. The board is held by its headers on
    the pins of the camera board; the posts carry it and take the force of the knob
    (front posts) and of the plugs. At the back left, a wall fills the notch of the
    deck below the charging port."""
    z0 = "lens_z"
    r = "socle_post_d / 2"
    rail_h = "3"
    solids = [b.cyl("Socle_post%d" % k, r, "pcbb_z - lens_z", x, y, z0) for k, (x, y) in enumerate(PCB_HOLES)]
    front = "pcb_fy - %s" % r
    solids += [
        b.box("Socle_rail_left", "socle_post_d", "outer_y - (%s)" % front, rail_h, "pcb_hx0 - %s" % r, front, z0),
        b.box("Socle_rail_right", "socle_post_d", "pcb_hy1 + %s - (%s)" % (r, front), rail_h, "pcb_hx1 - %s" % r, front, z0),
        b.box("Socle_front", "pcb_fx1 - pcb_hx0 + socle_post_d", "socle_post_d", rail_h, "pcb_hx0 - %s" % r, front, z0),
        b.box("Socle_back", "pcb_hx0 + %s - pcb_chg_x + pcb_chg_w / 2 - 0.3" % r, "4", rail_h,
              "pcb_chg_x - pcb_chg_w / 2 + 0.3", "outer_y - 4", z0),
        # flush with the back face of the deck; thinner behind the edge of the board
        b.box("Socle_port_wall", "pcb_chg_w - 0.6", "4 + deck_o", "pcbb_z - 1 - lens_z",
              "pcb_chg_x - pcb_chg_w / 2 + 0.3", "outer_y - 4", z0),
        b.box("Socle_port_wall_top", "pcb_chg_w - 0.6", "outer_y + deck_o - pcb_y0 - pcb_l - 0.5", "pcb_usbz - 3.75 - lens_z",
              "pcb_chg_x - pcb_chg_w / 2 + 0.3", "pcb_y0 + pcb_l + 0.5", z0),
    ]
    cuts = [b.cyl("Socle_pilot_%d" % k, "screw_pilot_d / 2", "8.5", x, y, "pcbb_z - 8") for k, (x, y) in enumerate(PCB_HOLES)]
    socle = b.cut("PcbSocle", b.fuse("Socle_solid", solids), cuts)

    # the board and everything that stands on it, for reference (the checks make sure that
    # nothing touches the printed parts)
    top, mod = "pcbt_z", "pcbt_z + pcb_pins"
    pcb = b.box("Ref_pcb_board_o", "pcb_w", "pcb_l", "pcb_t", "pcb_x0", "pcb_y0", "pcbb_z")
    holes = [b.cyl("Ref_pcb_hole%d" % k, "1.6", "pcb_t + 2", x, y, "pcbb_z - 1") for k, (x, y) in enumerate(PCB_HOLES)]
    oled_z = "pcbt_z + 8.5 + 2.54"
    refs = [
        b.cut("Ref_pcb_board", pcb, holes),
        b.box("Ref_pcb_hdr0", "2.54", "50.8", "hdr_h", "bd_xc - 12.7 - 1.27", "bd_y0 + 0.05", "pcbb_z - hdr_h"),
        b.box("Ref_pcb_hdr1", "2.54", "50.8", "hdr_h", "bd_xc + 12.7 - 1.27", "bd_y0 + 0.05", "pcbb_z - hdr_h"),
        b.box("Ref_pcb_charger", "17.5", "28", "1.2", "pcb_chg_x - 8.75", "pcb_y0 + 71.4", mod),
        b.box("Ref_pcb_charger_usb", "9", "7.3", "3.2", "pcb_chg_x - 4.5", "pcb_y0 + 93.7", "pcb_usbz - 1.6"),
        b.box("Ref_pcb_stepup", "17.5", "30", "5", "pcb_x0 + 43.55", "pcb_y0 + 35", mod),
        b.box("Ref_pcb_trimmer", "10.2", "10", "6.5", "pcb_x0 + 42.4", "pcb_y0 + 51.5", mod),
        b.box("Ref_pcb_trimmer_screw", "2.5", "2.5", "4", "pcb_x0 + 40.3", "pcb_y0 + 58.5", "%s + 1.2" % mod),
        b.box("Ref_pcb_q4", "19.5", "10.4", "4.7", "pcb_x0 + 2.4", "pcb_y0 + 56.3", top),
        b.box("Ref_pcb_q1", "19.5", "10.4", "4.7", "pcb_x0 + 2.4", "pcb_y0 + 42.8", top),
        b.box("Ref_pcb_q3", "19.5", "10.4", "4.7", "pcb_x0 + 70.4", "pcb_y0 + 57.8", top),
        b.cyl("Ref_pcb_c3", "3.2", "11.5", "pcb_x0 + 34.75", "pcb_y0 + 25.5", top),
        b.cyl("Ref_pcb_c4", "3.2", "11.5", "pcb_x0 + 59.75", "pcb_y0 + 75", top),
        b.cyl("Ref_pcb_buzzer", "6", "8.5", "pcb_bz_x", "pcb_bz_y", top),
        b.box("Ref_pcb_battery_plug", "14", "6", "5", "pcb_x0 - 7", "pcb_y0 + 30.5", top),
        b.box("Ref_pcb_strip_plug", "14", "6", "5", "pcb_x0 + pcb_w - 7", "pcb_y0 + 89", top),
        # control panel: screen board, its glass, the encoder, its bushing and shaft, a 16 mm knob
        b.box("Ref_pcb_screen", "oled096_pcb_w", "oled096_pcb_h", "1.2", "pcb_oled_x - oled096_pcb_w / 2",
              "pcb_ctl_y - oled096_pcb_h / 2", oled_z),
        b.box("Ref_pcb_screen_glass", "24", "17", "1.5", "pcb_oled_x - 12", "pcb_ctl_y - 8.5 + oled096_win_d", "%s + 1.2" % oled_z),
        b.box("Ref_pcb_screen_pins", "10.2", "2.6", "11.1", "pcb_oled_x - 5.1", "pcb_ctl_y + 10.2", top),
        b.box("Ref_pcb_encoder", "enc_body", "13.4", "7", "pcb_knob_x - enc_body / 2", "pcb_ctl_y - 6.7", top),
        b.cyl("Ref_pcb_bushing", "3.5", "6.6", "pcb_knob_x", "pcb_ctl_y", "pcbt_z + 7"),
        b.cyl("Ref_pcb_knob", "8", "15", "pcb_knob_x", "pcb_ctl_y", "pcbt_z + 13.6"),
    ]
    group("RefPcb", refs)
    return socle


def build_board(b):
    """Board holder (glued on the lid), its clamp (two screws) and the board
    itself, drawn for reference.

    The board lies camera down. The shield of its module and its two USB
    sockets rest on two raised faces of the holder; the camera, loose at the
    end of its ribbon, hangs in a pocket whose floor is its seat. The antenna
    end goes under two hooks, the board is folded down between its stops, then
    the clamp is screwed over the USB end: its lip presses on the back of the
    board, between the two rows of pins. Nothing covers the pins."""
    z0 = "lens_z"

    def side(name, s, inner, width, length, height, y, z):
        """A box beside the board centre line; 'inner' is how far its near face is from it."""
        x = "bd_xc + (%s)" % inner if s > 0 else "bd_xc - (%s) - (%s)" % (inner, width)
        return b.box(name, width, length, height, x, y, z)

    solids = [
        b.box("Hold_base", "2 * hold_hw", "hold_len", "hold_base", "hold_x0", "hold_y0", z0),
        # the two faces the board rests on: under the shield (around the camera pocket), under the USB sockets
        b.box("Hold_pad_shield", "shield_w + 1", "lens_a + cam_hs + cam_lead + 1.2", "hold_h",
              "bd_xc - shield_w / 2 - 0.5", "bd_y0 + 0.3", z0),
        b.box("Hold_pad_usb", "usb_pitch + usb_w + 1.6", "usb_l + usb_out - 0.9", "hold_h",
              "bd_xc - (usb_pitch + usb_w) / 2 - 0.8", "bd_y1 - usb_l + 0.3", z0),
    ]
    cuts = []
    post_w = "board_w / 2 + 0.4 - ant_w / 2 - hold_clr"
    for i, s in enumerate((-1, 1)):
        # antenna end: a post on each side of the antenna, with a hook over its edge; the part
        # of the post next to the board is low (the pin strips pass over it when the board is
        # folded down) and stops the board towards the front
        solids.append(side("Hold_post%d" % i, s, "ant_w / 2 + hold_clr", post_w, "ant_l - 2.4",
                           "hold_h + comp_h + 3.6", "bd_y0 - ant_l - 0.2", z0))
        solids.append(side("Hold_hook%d" % i, s, "ant_w / 2 + hold_clr - hook_reach", "hook_reach + 0.5", "ant_l - 2.4",
                           "3.25", "bd_y0 - ant_l - 0.2", "pcb_z + 0.35"))
        solids.append(side("Hold_stop%d" % i, s, "ant_w / 2 + hold_clr", post_w, "2.6 - hold_clr",
                           "hold_h + comp_h + 0.8", "bd_y0 - 2.6", z0))
        # USB end: a post beside each corner of the board, the clamp is screwed on them; a lip
        # of each post stops the board towards the back, beside the USB plugs
        solids.append(side("Hold_clamp_post%d" % i, s, "post_in", "clamp_post", "11",
                           "hold_h + comp_h + board_t + 1.5", "bd_y1 - 3", z0))
        solids.append(side("Hold_back%d" % i, s, "stop_in", "post_in - stop_in + 0.5", "2.5",
                           "hold_h + comp_h + board_t + 0.6", "bd_y1 + hold_clr", z0))
        cuts.append(b.cyl("Hold_pilot%d" % i, "screw_pilot_d / 2", "8.5", "bd_xc + %d * (post_in + clamp_post / 2)" % s,
                          "bd_y1 + 3.5", "pcb_top + 1.5 - 7.5"))
    # camera pocket: snug on three sides, longer towards the USB end; its floor is the seat of
    # the square base, the lens goes through the hole of the floor
    cuts += [
        b.box("Hold_cam_pocket", "2 * cam_hs", "2 * cam_hs + cam_lead", "cam_sq_h + cam_play + 1",
              "cx - cam_hs", "cy - cam_hs", "lens_z + hold_floor"),
        b.box("Hold_cam_entry", "2 * cam_hs + 0.8", "2 * cam_hs + cam_lead + 0.4", "1.6",
              "cx - cam_hs - 0.4", "cy - cam_hs - 0.4", "lens_z + hold_h - 0.6"),
        b.cyl("Hold_cam_hole_a", "cam_barrel_d / 2 + 0.3", "hold_floor + 2", "cx", "cy", "lens_z - 1"),
        b.cyl("Hold_cam_hole_b", "cam_barrel_d / 2 + 0.3", "hold_floor + 2", "cx", "cy + cam_lead", "lens_z - 1"),
        b.box("Hold_cam_hole_c", "cam_barrel_d + 0.6", "cam_lead", "hold_floor + 2",
              "cx - cam_barrel_d / 2 - 0.3", "cy", "lens_z - 1"),
        # the ribbon of the camera leaves the pocket towards its connector
        b.box("Hold_ribbon", "flex_w + 1.2", "3.5", "2.2", "cx - flex_w / 2 - 0.6",
              "cy + cam_hs + cam_lead - 0.5", "lens_z + hold_h - 1.2"),
        # locating pins, and room under the USB plugs
        b.cyl("Hold_pin_a", "pin_d / 2", "hold_h + 2", "bd_xc", "pin_ya", "lens_z - 1"),
        b.cyl("Hold_pin_b", "pin_d / 2", "hold_h + 2", "bd_xc", "pin_yb", "lens_z - 1"),
        b.box("Hold_plug_notch", "2 * stop_in", "9", "hold_base + 2", "bd_xc - stop_in",
              "bd_y1 + usb_out - 0.6", "lens_z - 1"),
    ]
    holder = b.cut("BoardHolder", b.fuse("Hold_solid", solids), cuts)

    # ---- clamp: a bar over the USB plugs, a foot on each post, a lip on the board.
    #      Printed upside down. It works as a toe clamp: the lip touches the board
    #      first, the screws then bring the feet down on the posts (0.5 mm).
    c_solids = [
        b.box("Clamp_bar_low", "2 * (post_in - 0.3)", "5", "1.2", "bd_xc - post_in + 0.3", "bd_y1 + 0.5", "pcb_top + 0.9"),
        b.box("Clamp_bar", "2 * (post_in + 0.85)", "5", "clamp_z1 - pcb_top - 2", "bd_xc - post_in - 0.85",
              "bd_y1 + 0.5", "pcb_top + 2"),
        b.box("Clamp_lip", "2 * toe_hw", "clamp_lip + 1", "clamp_z1 - pcb_top", "bd_xc - toe_hw", "bd_y1 - clamp_lip", "pcb_top"),
    ]
    c_cuts = []
    for i, s in enumerate((-1, 1)):
        c_solids.append(side("Clamp_foot%d" % i, s, "post_in + 0.35", "clamp_post - 0.35", "9",
                             "clamp_z1 - pcb_top - 2", "bd_y1 - 1", "pcb_top + 2"))
        c_cuts.append(b.cyl("Clamp_hole%d" % i, "screw_clear_d / 2", "clamp_z1 - pcb_top",
                            "bd_xc + %d * (post_in + clamp_post / 2)" % s, "bd_y1 + 3.5", "pcb_top + 1"))
    clamp = b.cut("BoardClamp", b.fuse("Clamp_solid", c_solids), c_cuts)

    # ---- the board and its camera, for reference (sizes of the Freenove board) ----
    def group(name, shapes):
        o = b.doc.addObject("Part::Compound", name)
        o.Links = shapes
        return o

    ref = [
        b.box("Ref_pcb", "board_w", "board_l", "board_t", "bd_x0", "bd_y0", "pcb_z"),
        b.box("Ref_module", "ant_w", "ant_l + 18.8", "0.85", "bd_xc - ant_w / 2", "bd_y0 - ant_l", "pcb_z - 0.9"),
        b.box("Ref_shield", "shield_w", "17.7", "comp_h - 0.9", "bd_xc - shield_w / 2", "bd_y0 + 0.4", "pcb_z - comp_h"),
        b.box("Ref_ribbon_socket", "17", "5.8", "2", "bd_xc - 8.5", "bd_y0 + 24.4", "pcb_z - 2"),
        b.box("Ref_sd_socket", "14.6", "14.5", "1.9", "bd_xc - 7.3", "bd_y0 + 0.3", "pcb_top"),
        b.box("Ref_sd_card", "11", "15", "1", "bd_xc - 5.5", "bd_y0 - 2.5", "pcb_top + 0.45"),
    ]
    for i, s in enumerate((-1, 1)):
        ref += [
            b.box("Ref_usb%d" % i, "usb_w", "usb_l + usb_out", "comp_h", "bd_xc + %d * usb_pitch / 2 - usb_w / 2" % s,
                  "bd_y1 - usb_l", "pcb_z - comp_h"),
            side("Ref_strip%d" % i, s, "board_w / 2 - 2.65", "2.54", "board_l - 0.1", "2.54", "bd_y0 + 0.05", "pcb_top"),
            side("Ref_pins%d" % i, s, "board_w / 2 - 1.7", "0.64", "board_l - 2", "6.1", "bd_y0 + 1", "pcb_top + 2.54"),
            side("Ref_tails%d" % i, s, "board_w / 2 - 1.7", "0.64", "board_l - 2", "1.5", "bd_y0 + 1", "pcb_z - 1.5"),
        ]
    board = group("RefBoard", ref)
    # the camera, against the shield (cam_play above its seat)
    cam = group("RefCamera", [
        b.box("Ref_cam_base", "cam_sq", "cam_sq", "cam_sq_h", "cx - cam_sq / 2", "cy - cam_sq / 2", "pcb_z - comp_h - cam_sq_h"),
        b.cyl("Ref_cam_barrel", "cam_barrel_d / 2", "cam_h - cam_sq_h - 1.4", "cx", "cy", "pcb_z - comp_h - cam_h + 1.4"),
        b.cyl("Ref_cam_lens", "3.35", "1.6", "cx", "cy", "pcb_z - comp_h - cam_h"),
        b.box("Ref_cam_ribbon", "flex_w", "8.5", "0.2", "cx - flex_w / 2", "cy + cam_sq / 2", "pcb_z - comp_h - 0.2"),
    ])
    return holder, clamp, board, cam


def build_model(doc, overrides=None):
    b = Builder(doc)
    sh = make_sheet(doc, overrides)

    # ---- 1. Hood: four walls, NO floor, doorway at the bottom of the front wall.
    #         Printed upside down (top face on the bed): every cut below only makes
    #         the walls thinner towards the table, so there is no bridge to print.
    outer = b.box("Hood_outer", "outer_x", "outer_y", "body_h")
    cavity = b.box("Hood_cavity", "inner_x", "inner_y", "body_h + 2", "wall_t", "wall_t", -1)
    # doorway: full cavity width, from the table up to door_z
    door = b.box("Hood_door", "inner_x", "wall_t + 2", "door_z + 1", "wall_t", -1, -1)
    # rebate under the side and back walls: the sled floor slides under their inner half
    rebate = b.box(
        "Hood_floor_rebate", "inner_x + 2 * floor_lap", "outer_y - wall_t + floor_lap + 1",
        "floor_t + clr + 1", "wall_t - floor_lap", -1, -1)
    # recess in the front face: seat of the door flange (its bottom is the end stop)
    recess = b.box(
        "Hood_door_recess", "outer_x - 2 * panel_sh", "panel_t + 1", "panel_h + clr + 1",
        "panel_sh", -1, -1)
    # groove in the top face for the rib of the hat
    groove = b.ring("Hood_groove", "rib_e - clr", "rib_e + rib_w + clr", "rib_h + 0.3 + 1", "body_h - rib_h - 0.3")
    hood_cuts = [cavity, door, rebate, recess, groove]
    switch = option(overrides, "sled_switch")
    if switch:
        # Sled switch: the reed stands in a pocket of the back wall, cut from the outside and
        # closed at the back (the wall stays light-tight); a shallow groove takes its two
        # wires up to the deck. Printed upside down, the pocket only ends with a short bridge.
        hood_cuts.append(b.box("Hood_reed_pocket", "reed_w", "reed_depth + 1", "reed_l",
                               "sw_x - reed_w / 2", "outer_y - reed_depth", "reed_z0"))
        hood_cuts.append(b.box("Hood_wire_groove", "reed_w", "wire_depth + 1", "body_h - reed_z0",
                               "sw_x - reed_w / 2", "outer_y - wire_depth", "reed_z0 + 1"))
    hood = b.cut("Hood", outer, hood_cuts)

    # ---- 2. Sled: floor + front door (flange + plug) + rim that locates the plate.
    s_floor = b.box("Sled_floor", "floor_w", "floor_len", "floor_t", "floor_x0", "panel_t", 0)
    s_flange = b.box(
        "Sled_flange", "outer_x - 2 * (panel_sh + clr)", "panel_t", "panel_h", "panel_sh + clr", 0, 0)
    s_plug = b.box(
        "Sled_plug", "inner_x - 2 * clr", "wall_t - panel_t", "door_z - clr", "wall_t + clr", "panel_t", 0)
    rim_o = b.box("Sled_rim_o", "inner_x - 2 * clr", "inner_y - clr", "rib_h", "wall_t + clr", "wall_t", "floor_t")
    rim_i = b.box(
        "Sled_rim_i", "plate_x + 2 * clr", "plate_y + 2 * clr", "rib_h + 2",
        "plate_o - clr", "plate_o - clr", "floor_t - 1")
    s_rim = b.cut("Sled_rim", rim_o, [rim_i])
    # pull tab in front of the door, flat on the table, with a lip to hook a finger
    s_tab = b.box("Sled_tab", "tab_w", "tab_len + 1", "floor_t", "cx - tab_w / 2", "0 - tab_len", 0)
    s_lip = b.box("Sled_tab_lip", "tab_w", "3", "floor_t + tab_lip", "cx - tab_w / 2", "0 - tab_len", 0)
    sled_solids = [s_floor, s_flange, s_plug, s_rim, s_tab, s_lip]
    if switch:
        # magnet glued in a blind pocket under the floor, at the back edge: with the sled
        # pushed in it lies right under the lower end of the reed switch
        s_mag = b.cyl("Sled_magnet_pocket", "mag_d / 2 + 0.1", "mag_t + 0.2 + 1", "sw_x", "mag_y", -1)
        sled = b.cut("Sled", b.fuse("Sled_solid", sled_solids), [s_mag])
    else:
        sled = b.fuse("Sled", sled_solids)

    # ---- 3. White plates dropped on the sled, inside the rim. One plate for the
    #         vial (daily use), one calibration plate per card (once in a while).
    def plate(name, cutters):
        base = b.box(name + "_base", "plate_x", "plate_y", "plate_t", "plate_o", "plate_o", "floor_t")
        return b.cut(name, base, cutters)

    v_rec = b.cyl("PV_vial_recess", "vial_pr", "vial_depth + 1", "cx", "cy", "z_ref - vial_depth")
    # Second vial type: narrower step, same centre, vial2_step deeper
    v_rec2 = b.cyl("PV_vial2_recess", "vial2_pr", "vial_depth + vial2_step + 1", "cx", "cy",
                   "z_ref - vial_depth - vial2_step")
    w_a = b.box("PV_witness_a", "wit_w", "wit_h", "wit_depth + 1", "wit_x0", "wit_ya", "z_ref - wit_depth")
    w_b = b.box("PV_witness_b", "wit_w", "wit_h", "wit_depth + 1", "wit_x0", "wit_yb", "z_ref - wit_depth")
    plate_vial = plate("PlateVial", [v_rec, v_rec2, w_a, w_b])

    def engraving(name, pw, ph, py0):
        """Kit name (and outline file) engraved in the floor of the card pocket.
        Their size is fixed when the script runs; their place follows the sheet."""
        text, key, pictogram = KIT_ENGRAVING[name]
        p = lambda n: float(sh.get(n))
        depth = p("engrave_d") + 0.5  # rises into the pocket: a clean cut
        pocket_w, pocket_h = p(pw), p(ph)
        logo = logo_path(key, pictogram)
        text_h = min(p("text_h"), pocket_h * (0.25 if logo else 0.5))
        shapes = []
        txt = text_solid(text, text_h, depth)
        if txt.BoundBox.XLength > pocket_w * 0.9:
            txt.scale(pocket_w * 0.9 / txt.BoundBox.XLength)
        gap = pocket_h * 0.06
        notch = 7.0 + 2.0  # finger notch at the far (+Y) edge of the pocket, kept clear
        if logo:
            logo_h = pocket_h - notch - txt.BoundBox.YLength - 3 * gap
            lg = outline_solid(logo, pocket_w * 0.8, logo_h, depth)
            # logo on top (+Y = far side), name under it, both below the notch
            total = lg.BoundBox.YLength + gap + txt.BoundBox.YLength
            shift = -notch / 2
            lg.translate(App.Vector(0, shift + total / 2 - lg.BoundBox.YLength / 2, 0))
            txt.translate(App.Vector(0, shift - total / 2 + txt.BoundBox.YLength / 2, 0))
            shapes.append(lg)
        shapes.append(txt)
        obj = doc.addObject("Part::Feature", name + "_engraving")
        obj.Shape = Part.makeCompound(shapes)
        obj.setExpression("Placement.Base.x", X("cx"))
        obj.setExpression("Placement.Base.y", X("%s + %s / 2" % (py0, ph)))
        obj.setExpression("Placement.Base.z", X("z_ref - card_t - 0.3 - engrave_d"))
        return obj

    def cal_plate(name, pw, ph, px0, py0):
        pocket = b.box(name + "_card_pocket", pw, ph, "card_t + 0.3 + 1", px0, py0, "z_ref - card_t - 0.3")
        notch = b.cyl(name + "_finger_notch", "7", "3.5", "cx", "%s + %s" % (py0, ph), "z_ref - 2.5")
        return plate(name, [pocket, notch, engraving(name, pw, ph, py0)])

    plate_rs = cal_plate("PlateRedSea", "rs_pw", "rs_ph", "rs_x0", "rs_y0")
    plate_co = cal_plate("PlateColombo", "co_pw", "co_ph", "co_x0", "co_y0")

    # ---- 4. Diffuser sheet (flat, with the viewing hole), lies on the hood top ----
    sheet = b.box("Dif_sheet", "sheet_x", "sheet_y", "diff_t", "rib_e + rib_w + clr", "rib_e + rib_w + clr", "body_h")
    d_hole = b.cyl("Dif_hole", "aperture_d / 2", "diff_t + 2", "cx", "cy", "body_h - 1")
    diffuser = b.cut("Diffuser", sheet, [d_hole])

    # ---- 5. Hat: LED plenum frame + lid + camera tube + rib, in one part -------
    # Printed upside down (lid on the bed): frame walls, tube and rib grow upwards.
    h_outer = b.box("Hat_outer", "outer_x", "outer_y", "frame_h + lid_t", 0, 0, "frame_z")
    h_open = b.box("Hat_open", "inner_x", "inner_y", "frame_h + 1", "wall_t", "wall_t", "frame_z - 1")
    # seat of the diffuser sheet, in the inner edge of the frame bottom
    h_seat = b.box(
        "Hat_diffuser_seat", "outer_x - 2 * (rib_e + rib_w)", "outer_y - 2 * (rib_e + rib_w)",
        "diff_t + 0.1 + 1", "rib_e + rib_w", "rib_e + rib_w", "frame_z - 1")
    if option(overrides, "led_cable"):
        # the wires of the LED strip go up through the lid, into the deck, behind the relay
        h_cable = b.cyl("Hat_cable", "cable_d / 2", "lid_t + 2", "led_hx", "led_hy", "lid_z - 1")
    else:
        h_cable = b.cyl("Hat_cable", "cable_d / 2", "wall_t + 2", "cx", "outer_y - wall_t - 1", "frame_z + frame_h / 2",
                        axis="y")
    h_lens = b.cyl("Hat_lens_hole", "lens_hole_d / 2", "lid_t + 2", "cx", "cy", "lid_z - 1")
    # on the lid (the face on the bed when the hat is printed): two blind holes for the
    # locating pins of the board holder, and the outline of each glued part as a thin groove
    def outline(name, x0, y0, w, l):
        o = b.box(name + "_o", "(%s) + 2 * (0.15 + mark_w)" % w, "(%s) + 2 * (0.15 + mark_w)" % l, "mark_d + 1",
                  "(%s) - 0.15 - mark_w" % x0, "(%s) - 0.15 - mark_w" % y0, "lens_z - mark_d")
        i = b.box(name + "_i", "(%s) + 0.3" % w, "(%s) + 0.3" % l, "mark_d + 3",
                  "(%s) - 0.15" % x0, "(%s) - 0.15" % y0, "lens_z - mark_d - 1")
        return b.cut(name, o, [i])

    h_marks = [
        b.cyl("Hat_pin_a", "pin_d / 2", "pin_depth + 1", "bd_xc", "pin_ya", "lens_z - pin_depth"),
        b.cyl("Hat_pin_b", "pin_d / 2", "pin_depth + 1", "bd_xc", "pin_yb", "lens_z - pin_depth"),
        outline("Hat_mark_holder", "hold_x0", "hold_y0", "2 * hold_hw", "hold_len"),
    ]
    if option(overrides, "deck_battery"):
        h_marks.append(outline("Hat_mark_tray", "tray_x0 - rim_t", "tray_y0 - rim_t", "tray_x + 2 * rim_t", "tray_y + 2 * rim_t"))
    if usbc_panel_on(overrides):
        # the USB-C mount is placed by its wall, flush with the back face: its outline stops short of it
        h_marks.append(outline("Hat_mark_usbc", "usbm_x0", "usbm_y0", "usbm_w", "13 - 2.5"))
    if power_on(overrides) == 1:
        h_marks += [
            outline("Hat_mark_boost", "boost_x0 - board_clr - 1.6", "boost_y0 - board_clr - 1.6", "bst_pl + 3.2", "bst_pw + 3.2"),
            outline("Hat_mark_relay", "relay_x0 - 0.25 - rly_t", "relay_y0 - 0.25 - rly_t", "rly_pw + 2 * rly_t",
                    "rly_pl + 2 * rly_t"),
        ]
    elif power_on(overrides) == 2:
        # the socle: its two rails (the other bars are placed by them); the left one goes to the
        # back edge, its outline stops short of it
        h_marks += [outline("Hat_mark_socle0", "pcb_hx0 - socle_post_d / 2", "pcb_fy - socle_post_d / 2", "socle_post_d",
                            "outer_y - 4 - pcb_fy + socle_post_d / 2"),
                    outline("Hat_mark_socle1", "pcb_hx1 - socle_post_d / 2", "pcb_fy - socle_post_d / 2", "socle_post_d",
                            "pcb_hy1 - pcb_fy + socle_post_d")]
    h_shell = b.cut("Hat_shell", h_outer, [h_open, h_seat, h_cable, h_lens] + h_marks)
    h_rib = b.ring("Hat_rib", "rib_e", "rib_e + rib_w", "rib_h", "frame_z - rib_h")
    t_out = b.cyl("Tub_o", "aperture_d / 2 + 1.6", "frame_h - diff_t", "cx", "cy", "body_h + diff_t")
    t_in = b.cyl("Tub_i", "aperture_d / 2", "frame_h - diff_t + 2", "cx", "cy", "body_h + diff_t - 1")
    tube = b.cut("Hat_tube", t_out, [t_in])
    if switch:
        h_wires = b.box("Hat_wire_groove", "reed_w", "wire_depth + 1", "frame_h + lid_t + 2",
                        "sw_x - reed_w / 2", "outer_y - wire_depth", "frame_z - 1")
        hat = b.cut("Hat", b.fuse("Hat_solid", [h_shell, h_rib, tube]), [h_wires])
    else:
        hat = b.fuse("Hat", [h_shell, h_rib, tube])

    # ---- 6. Board holder glued on the lid, its clamp, and the board for reference ----
    holder, clamp, ref_board, ref_cam = build_board(b)

    # ---- 7. Top deck: cover over the electronics, control panel, battery tray ----
    parts = {"Hood": hood, "Sled": sled, "PlateVial": plate_vial, "PlateRedSea": plate_rs,
             "PlateColombo": plate_co, "Diffuser": diffuser, "Hat": hat, "BoardHolder": holder}
    parts.update(build_deck(b, overrides))
    parts["TopPanel"] = build_panel(b, overrides)
    if option(overrides, "deck_button_type") == 3 and power_on(overrides) != 2:
        # the rotary encoder under the panel and the screen board on its posts, for
        # reference (the checks make sure nothing inside the deck touches them)
        refs = [b.box("Ref_knob_body", "enc_body", "enc_body", "enc_h", "enc_x - enc_body / 2", "ctl_cy - enc_body / 2",
                      "deck_z1 - enc_h")]
        if option(overrides, "deck_screen") == 1 and b.value("oled096_hole_px") > 0:
            wx = "open_x0 + 3 + scr_rim_t + scr_clr + oled096_pcb_w / 2"
            refs.append(b.box("Ref_screen_pcb", "oled096_pcb_w", "oled096_pcb_h", "1.2", "(%s) - oled096_pcb_w / 2" % wx,
                              "ctl_cy - oled096_pcb_h / 2", "deck_z1 - scr_glass_t - 1.2"))
            # its pins, soldered upright on the back, at the far edge
            refs.append(b.box("Ref_screen_pins", "11", "2.6", "9", "(%s) - 5.5" % wx, "ctl_cy + oled096_pcb_h / 2 - 3.5",
                              "deck_z1 - scr_glass_t - 10.2"))
        o = b.doc.addObject("Part::Compound", "RefPanel")
        o.Links = refs
    parts["BoardClamp"] = clamp
    if power_on(overrides):
        parts.update(build_power(b, power_on(overrides), usbc_panel_on(overrides), option(overrides, "relay_holes")))

    doc.recompute()
    return sh, parts


def die(msg):
    """freecadcmd swallows SystemExit messages, so print and exit explicitly.
    In the FreeCAD window (run as a macro), raise instead of closing FreeCAD."""
    if App.GuiUp:
        raise RuntimeError(msg)
    print("ERROR: " + msg)
    sys.stdout.flush()
    os._exit(1)


# Display colours of the parts in the FreeCAD window
PART_COLOURS = {
    "Hood": (0.25, 0.25, 0.25),
    "Sled": (0.18, 0.43, 0.64),
    "PlateVial": (0.95, 0.95, 0.95),
    "PlateRedSea": (0.95, 0.95, 0.95),
    "PlateColombo": (0.95, 0.95, 0.95),
    "Diffuser": (0.91, 0.77, 0.48),
    "Hat": (0.42, 0.42, 0.42),
    "BoardHolder": (0.1, 0.1, 0.1),
    "TopDeck": (0.3, 0.3, 0.33),
    "TopPanel": (0.18, 0.43, 0.64),
    "BatteryTray": (0.1, 0.1, 0.1),
    "BoardClamp": (0.85, 0.45, 0.1),
    "RefBoard": (0.1, 0.4, 0.25),
    "RefCamera": (0.25, 0.25, 0.28),
    "UsbMount": (0.1, 0.1, 0.1),
    "BoostTray": (0.1, 0.1, 0.1),
    "RelayMount": (0.1, 0.1, 0.1),
    "CableDuct": (0.15, 0.15, 0.15),
    "RefUsbC": (0.2, 0.2, 0.2),
    "RefBoost": (0.15, 0.3, 0.6),
    "RefRelay": (0.2, 0.4, 0.75),
    "PcbSocle": (0.1, 0.1, 0.1),
    "RefPcb": (0.1, 0.45, 0.3),
}


def style_for_gui(doc, parts):
    """Only the final parts are shown; the primitives and booleans they are
    built from stay hidden in the tree. Without the FreeCAD window (freecadcmd)
    only what is shown is saved: no colours."""
    finals = {obj.Name for obj in parts.values()} | set(REFERENCE)
    for obj in doc.Objects:
        if obj.Name != "Params":
            obj.Visibility = obj.Name in finals and obj.Name not in ("PlateRedSea", "PlateColombo")
        vo = getattr(obj, "ViewObject", None) if App.GuiUp else None
        if vo is not None and obj.Name in finals:
            vo.ShapeColor = PART_COLOURS.get(obj.Name, (0.8, 0.8, 0.8))
            if obj.Name == "Diffuser":
                vo.Transparency = 50
            elif obj.Name in ("TopDeck", "TopPanel") and doc.getObject("RefPcb"):
                vo.Transparency = 70        # to see the main board through its cover
    if not App.GuiUp:
        return
    import FreeCADGui as Gui

    Gui.SendMsgToActiveView("ViewFit")
    Gui.activeDocument().activeView().viewIsometric()


def apply_overrides(sh, overrides):
    for k, v in overrides.items():
        if k not in ALIASES or k in {d[0] for d in DERIVED}:
            die("Unknown or derived parameter: %s" % k)
        sh.set(find_cell(sh, k), repr(float(v)))


def refresh(doc):
    """Recompute after a parameter edit (dependents follow through cell references)."""
    doc.recompute()
    doc.recompute()


def param(sh, name):
    return float(sh.get(name))


def panel_errors(p, screen, buttons, leds, knob=False):
    """What does not fit on a control panel with this screen and these buttons and LEDs."""
    errors = []
    if knob:
        buttons = 0
        right = p("open_x0") + p("open_w")
        if p("enc_x") + p("enc_body") / 2 + 1 > right or p("enc_body") + 2 > p("open_d"):
            errors.append("the rotary encoder does not fit in the panel opening")
        if not p("enc_lug_r") - 1.3 > p("enc_d") / 2 + 0.8:
            errors.append("enc_lug_r too small: the ring of the lug would cut into the bushing hole")
        left = p("enc_x") - p("enc_body") / 2 - 1
        if leds and p("led_x") + p("led_d") / 2 + 1.5 > left:
            errors.append("the LED holes touch the rotary encoder")
        if screen in SCREENS:
            pre = SCREENS[screen]
            if p("open_x0") + 3 + p(pre + "_pcb_w") + 2 * (p("scr_clr") + p("scr_rim_t")) + 1 > \
                    (p("led_x") - p("led_d") / 2 if leds else left):
                errors.append("screen, LEDs and rotary encoder do not fit side by side: increase ctl_w")
    if screen == 1 and p("oled096_hole_px") > 0:
        if p("oled096_hole_px") >= p("oled096_pcb_w") or p("oled096_hole_py") >= p("oled096_pcb_h"):
            errors.append("the holes of the 0.96 in screen are outside its board")
        if p("scr_glass_t") + p("ctl_t") - 0.8 < 2.5:
            errors.append("the screws of the screen would hold in less than 2.5 mm: raise scr_glass_t or ctl_t")
    if screen in SCREENS:
        pre = SCREENS[screen]
        frame_w = p(pre + "_pcb_w") + 2 * (p("scr_clr") + p("scr_rim_t"))
        frame_h = p(pre + "_pcb_h") + 2 * (p("scr_clr") + p("scr_rim_t"))
        if frame_h > p("open_d"):
            errors.append("the screen board is taller than the panel opening: increase ctl_d")
        used = 3 + frame_w
        if buttons or leds:
            # the buttons come from the right, the LEDs sit between them and the screen
            left = p("led_x") - p("led_d") / 2 if leds else p("btn_x0") - (buttons - 1) * p("btn_pitch") - p("mx_cut") / 2 - 1.5
            if p("open_x0") + used + 1 > left:
                errors.append("screen, LEDs and buttons do not fit side by side: increase ctl_w")
    if leds and buttons == 3 and p("led_x") + p("led_d") / 2 + 1.5 > p("btn_x0") - 2 * p("btn_pitch") - p("mx_cut") / 2:
        errors.append("the LED holes touch the third button: increase btn_pitch or ctl_w")
    return errors


def check_design(sh):
    """Fail early on impossible layouts, print an optical sanity report."""
    p = lambda n: param(sh, n)
    errors = []
    if p("wit_gap") < 4:
        errors.append("wit_gap must be at least 4 mm between the vial recess and a witness patch")
    if p("engrave_d") > p("plate_t") - p("card_t") - 0.3 - 2:
        errors.append("engrave_d leaves less than 2 mm under the card pocket engraving")
    if p("wit_depth") > p("plate_t") - 2:
        errors.append("wit_depth leaves less than 2 mm of plate under the witness pocket")
    if p("vial2_pr") > p("vial_pr") - 1:
        errors.append("the second vial must be at least 2 mm narrower than the first (it sits in a step)")
    if p("vial_depth") + p("vial2_step") > p("plate_t") - 2:
        errors.append("the second vial recess leaves less than 2 mm of plate under it")
    if p("vial_depth") > p("plate_t") - 2:
        errors.append("vial_depth leaves less than 2 mm of plate under the recess")
    if p("plate_x") < p("content_x") + 6 or p("plate_y") < p("content_y") + 6:
        errors.append("white plate too small for its pockets: increase pad_x / pad_y")
    # board holder and clamp
    if p("hold_x0") < 2 or p("hold_x0") + 2 * p("hold_hw") > p("outer_x") - 2:
        errors.append("the board holder falls outside the lid (X): reduce board_w or clamp_post, or increase pad_x")
    if p("hold_y0") < 2 or p("hold_y0") + p("hold_len") > p("outer_y") - 2:
        errors.append("the board holder falls outside the lid (Y): reduce board_l or lens_a, or increase pad_y")
    if p("lens_hole_d") > p("aperture_d"):
        errors.append("lens_hole_d must not exceed aperture_d")
    hole_reach = p("cam_barrel_d") / 2 + 0.3 + p("cam_lead")     # the lens swings through the lid when the board is folded down
    if p("lens_hole_d") / 2 < hole_reach - 0.2:
        errors.append("lens_hole_d too small: the lens needs %.1f mm when the board is folded down" % (2 * hole_reach))
    if p("cy") - p("pin_ya") - p("pin_d") / 2 - p("lens_hole_d") / 2 < 1.5:
        errors.append("lens_hole_d too large: less than 1.5 mm of lid between it and the locating pin")
    if p("pin_ya") - p("pin_d") / 2 - p("bd_y0") - 0.3 < 0.8 or p("cy") - p("cam_hs") - 0.4 - p("pin_ya") - p("pin_d") / 2 < 1.2:
        errors.append("no room for the locating pin in front of the camera pocket: lens_a is too small")
    if p("pin_depth") > p("lid_t") - 0.8:
        errors.append("pin_depth leaves less than 0.8 mm of lid under the locating pins (light)")
    if p("mark_d") > p("lid_t") - 2 or p("mark_d") <= 0 or p("mark_w") <= 0:
        errors.append("mark_d and mark_w must be positive, and mark_d must leave 2 mm of lid")
    if p("cam_barrel_d") + 0.6 > 2 * p("cam_hs") - 0.2:
        errors.append("cam_barrel_d too large: no seat left under the corners of the camera base")
    if p("cam_lead") < 0.15 * (p("comp_h") + p("cam_h") + p("cam_play")):
        errors.append("cam_lead too small: the camera could not swing into its pocket when the board is folded down "
                      "(%.1f mm at least; validate_chamber.py tries it)" % (0.15 * (p("comp_h") + p("cam_h") + p("cam_play"))))
    if p("cam_h") - p("cam_sq_h") - p("cam_play") > p("hold_floor") + p("lid_t"):
        errors.append("the lens would stick out under the lid: raise hold_floor")
    side_room = (p("shield_w") + 1) / 2 - abs(p("cx") - p("bd_xc")) - p("cam_hs") - 0.4
    if side_room < 1.2:
        errors.append("the camera pocket leaves less than 1.2 mm of the face under the shield: shield_w too small")
    if p("hook_reach") > 1.5 or p("hook_reach") - p("hold_clr") < 0.8:
        errors.append("hook_reach must be at most 1.5 mm (overhang) and hold the antenna over 0.8 mm at least")
    if p("ant_l") < 5:
        errors.append("ant_l under 5 mm: no room for the hooks of the board holder")
    if p("ant_w") / 2 + p("hold_clr") > p("board_w") / 2 - 2:
        errors.append("the antenna is nearly as wide as the board: no room for the posts of the hooks")
    if p("stop_in") > p("post_in") - 0.8:
        errors.append("the USB plugs leave no room for the back stops of the board: reduce plug_w or usb_pitch")
    if p("toe_hw") < 4:
        errors.append("board too narrow for the lip of the clamp")
    if p("hold_h") + p("comp_h") / 2 - 3.75 < 0.3:
        errors.append("a USB plug would touch the lid (its body is up to 7.5 mm thick): raise hold_floor")
    if p("hold_base") > p("hold_h") - 1.5:
        errors.append("hold_base too thick: the parts of the board would touch the base of the holder")
    if p("clamp_t") < 2.6 or p("clamp_post") < 6:
        errors.append("clamp_t must be at least 2.6 mm and clamp_post at least 6 mm")
    if not 0.8 <= p("clamp_lip") <= 3:
        errors.append("clamp_lip must be between 0.8 and 3 mm")
    # wires plugged on the pins: strip 2.54, a Dupont housing of 14 mm, 5 mm for the bend of the wire
    wires_top = p("pcb_top") + 2.54 + 14 + 5
    if wires_top > p("deck_top_z"):
        errors.append("deck_h too low for wires plugged on the pins of the board: %.0f mm needed" % (
            wires_top - p("lens_z")))
    # door and sled
    if p("door_clr") < 3:
        errors.append("door_clr must be at least 3 mm above the vial")
    if p("panel_h") + p("clr") > p("body_h") - p("rib_h") - 0.3 - 5:
        errors.append("doorway too tall for the hood (less than 5 mm of full wall left under the groove): raise lens_height")
    if p("wall_t") - p("panel_sh") - p("clr") < 2:
        errors.append("door flange overlaps the side walls by less than 2 mm: reduce panel_sh or increase wall_t")
    if p("panel_sh") < 1.2:
        errors.append("panel_sh under 1.2 mm leaves a shoulder too thin to print")
    if p("panel_t") > p("wall_t") - 2 or p("panel_t") < 1.5:
        errors.append("panel_t must be between 1.5 mm and wall_t - 2 mm")
    if p("floor_lap") > p("wall_t") - 2 or p("floor_lap") - p("clr") < 1.5:
        errors.append("floor_lap must leave 2 mm of wall on the table and overlap by at least 1.5 mm")
    if p("tab_w") > p("outer_x") - 2 * (p("panel_sh") + p("clr")):
        errors.append("tab_w wider than the door flange")
    # top deck and control panel
    screen = int(round(p("deck_screen")))
    buttons = int(round(p("deck_buttons")))
    if screen not in (0, 1, 2, 3) or not 0 <= buttons <= 3:
        errors.append("deck_screen must be 0..3 and deck_buttons 0..3")
    if int(round(p("deck_leds"))) not in (0, 1, 3):
        errors.append("deck_leds must be 0, 1 or 3")
    if p("ctl_lap") < 5:
        errors.append("ctl_lap under 5 mm leaves no room for the panel screws")
    if p("ctl_x0") < 1 or p("ctl_y0") + p("ctl_d") > p("outer_y") - 1 or p("ctl_y0") < 1:
        errors.append("the control panel does not fit on the deck top: reduce ctl_w / ctl_d")
    knob = int(round(p("deck_button_type"))) == 3
    if int(round(p("deck_button_type"))) not in (1, 2, 3):
        errors.append("deck_button_type must be 1, 2 or 3")
    errors += panel_errors(p, screen, buttons, int(round(p("deck_leds"))), knob)
    if knob and p("deck_h") < p("enc_h") + 8:
        errors.append("deck_h too small for the rotary encoder")
    if buttons and int(round(p("deck_button_type"))) == 1:
        if p("deck_h") < 24:
            errors.append("deck_h under 24 mm: keyboard switches would touch the camera board")
        if p("ctl_t") <= p("mx_plate_t"):
            errors.append("ctl_t must be thicker than mx_plate_t")
    if p("snd_y") - p("speaker_d") / 2 - 2 < p("ctl_y0") + p("ctl_d") and p("deck_sound") == 2 and \
            p("snd_x") - p("speaker_d") / 2 - 2 < p("ctl_x0") + p("ctl_w"):
        errors.append("the speaker overlaps the control panel: move it with sound_x / sound_y")
    battery = int(round(p("deck_battery")))
    if battery not in (0, 1, 2):
        errors.append("deck_battery must be 0, 1 or 2")
    if int(round(p("deck_power"))) not in (0, 1, 2) or int(round(p("led_cable"))) not in (0, 1):
        errors.append("deck_power must be 0, 1 or 2 and led_cable 0 or 1")
    if battery:
        if p("tray_x0") + p("tray_x") + p("rim_t") + 0.15 + p("mark_w") + 1 > p("hold_x0") - 0.15 - p("mark_w"):
            errors.append("the battery tray is too close to the board holder: reduce batt_w")
        if p("tray_y0") - p("rim_t") < p("deck_rest") + 1:
            errors.append("battery and charger board do not fit one behind the other on the lid: reduce batt_l or chg_board_l")
        if p("batt_edge") < p("deck_rest") + 1:
            errors.append("batt_edge too small: the battery tray would be under a corner block of the deck")
    if battery == 1:
        if p("chg_pw") > p("tray_x") - 4:
            errors.append("the charger board is nearly as wide as the battery: its pocket does not fit behind the tray")
        if p("chg_x") + p("chg_w") / 2 + 2 > p("bd_xc") - p("usb_notch") / 2 - 1:
            errors.append("less than 2 mm of wall between the charger port and the cable notch of the deck: reduce batt_w or usb_notch")
        if p("chg_x") - p("chg_w") / 2 < p("deck_rest") + 2:
            errors.append("the charger port is under a corner block of the deck: increase batt_edge")
        if p("chg_board_w") < 14:
            errors.append("chg_board_w under 14 mm: no wall left on each side of the wires of the battery")
        if p("deck_power") == 2:
            # main board on its socle
            r = p("socle_post_d") / 2
            if screen not in (0, 1) or not knob:
                errors.append("the main board carries a 0.96 in screen and a knob: deck_screen 0 or 1, deck_button_type 3")
            if p("pcb_hx0") - r < p("tray_x0") + p("tray_x") + p("rim_t") + 0.2 or p("pcb_hx0") + r > p("hold_x0") - 0.2:
                errors.append("the left rail of the socle does not fit between the battery tray and the board holder")
            if p("pcb_hx1") - r < p("hold_x0") + 2 * p("hold_hw") + 0.2:
                errors.append("the right rail of the socle runs into the board holder")
            if p("pcb_fy") + r > p("hold_y0") - 0.5 or p("pcb_fy") - r < p("deck_rest") + 0.5:
                errors.append("the front bar of the socle does not fit in front of the board holder")
            for hx, hy in ((p("pcb_hx0"), p("pcb_hy0")), (p("pcb_hx1"), p("pcb_hy1")), (p("pcb_fx0"), p("pcb_fy")),
                           (p("pcb_fx1"), p("pcb_fy"))):
                if not (p("pcb_x0") + 3 < hx < p("pcb_x0") + p("pcb_w") - 3 and p("pcb_y0") + 3 < hy < p("pcb_y0") + p("pcb_l") - 3):
                    errors.append("a hole of the main board is less than 3 mm from its edge")
            if p("pcbt_z") + 12.5 > p("deck_top_z"):
                errors.append("no room for the parts of the main board under the deck top: raise deck_h or lower hdr_h")
            gap = p("deck_z1") - (p("pcbt_z") + 8.5 + 2.54 + 1.2 + 1.5)
            if not 0.3 <= gap <= 4:
                errors.append("the screen of the main board is %.1f mm under the panel (0.3 to 4): change deck_h or hdr_h" % gap)
            if p("pcbb_z") < p("clamp_z1") + 2:
                errors.append("the main board would sit on the clamp of the camera board: hdr_h is too small")
            if p("pcb_y0") > p("bd_y0") or p("pcb_y0") + p("pcb_l") < p("bd_y1"):
                errors.append("the main board does not cover the pins of the camera board")
            for name, x, half in (("screen", p("pcb_oled_x"), p("oled096_pcb_w") / 2), ("knob", p("pcb_knob_x"), p("pcb_knob_hole") / 2)):
                if x - half < p("open_x0") or x + half > p("open_x0") + p("open_w"):
                    errors.append("the %s of the main board is not under the opening of the deck" % name)
        panel = p("deck_power") == 1 and p("usbc_panel") == 1
        if int(round(p("usbc_panel"))) not in (0, 1) or int(round(p("relay_holes"))) not in (2, 4):
            errors.append("usbc_panel must be 0 or 1 and relay_holes 2 or 4")
        if p("deck_power") == 1:
            # power modules on the lid
            relay4 = int(round(p("relay_holes"))) == 4
            if relay4 and p("relay_x0") + p("relay_w") + p("rly_t") + 0.25 > p("outer_x") - p("deck_rest") - 0.5 and \
                    p("relay_y0") + p("relay_l") > p("outer_y") - p("deck_rest") - 1:
                errors.append("the relay mount runs into a corner block of the deck: reduce relay_dx or relay_y0")
            if relay4 and p("relay_x0") + p("relay_w") + p("rly_t") + 0.25 > p("outer_x") - 1:
                errors.append("the relay board sticks out of the lid: reduce relay_dx or relay_w")
            if relay4 and 2 * p("relay_hole_edge") + 4 > min(p("relay_w"), p("relay_l")):
                errors.append("relay_hole_edge too large for the relay board")
        if p("deck_power") == 1 and panel:
            if p("usbm_x0") < p("chg_x0") + p("chg_pw") + p("rim_t") + 0.5:
                errors.append("the USB-C mount runs into the charger pocket: increase usbc_x")
            if p("usbm_x0") + p("usbm_w") > p("bd_xc") - p("usb_notch") / 2 - 1:
                errors.append("the USB-C mount runs into the cable notch of the camera board: reduce usbc_x")
            if p("usbm_y0") < p("hold_y0") + p("hold_len") + 0.5 and p("usbm_x0") + p("usbm_w") > p("hold_x0") - 0.5:
                errors.append("the USB-C mount runs into the board holder")
            if p("usbz") - p("usbc_flange_h") / 2 < p("lens_z") + 1.5:
                errors.append("usbc_z too low: the flange of the socket would touch the lid")
            if p("usbz") + p("usbc_flange_h") / 2 + 1 > p("deck_top_z"):
                errors.append("usbc_z too high for the deck")
            if not 0.8 <= p("usbc_panel_t") <= 3:
                errors.append("usbc_panel_t must be between 0.8 and 3 mm")
        if p("deck_power") == 1:
            if p("dct_lx") < p("tray_x0") + p("tray_x") + p("rim_t") + 0.1 or \
                    p("dct_lx") + p("dct_o") > p("hold_x0") - 0.1:
                errors.append("the cable duct does not fit between the battery tray and the board holder: "
                              "reduce duct_w or duct_wall, or batt_w")
            if p("boost_y0") - p("board_clr") - 1.6 < p("deck_rest") + 0.5:
                errors.append("the step-up pocket runs into a corner block of the deck: increase boost_y0")
            if p("dct_by") + p("dct_o") > p("hold_y0") - 0.5 or p("dct_by") + p("dct_o") > p("tray_y0") - p("rim_t") + 50:
                errors.append("the front arm of the cable duct runs into the board holder: reduce boost_w or boost_y0")
            if p("boost_x0") + p("boost_l") > p("dct_rx") - 0.5 or p("boost_x0") < p("dct_lx") + p("dct_o"):
                errors.append("the step-up board must sit between the two arms of the cable duct")
            if p("relay_x0") - 0.25 - p("rly_t") < p("hold_x0") + 2 * p("hold_hw") + 0.2:
                errors.append("the relay mount runs into the board holder: increase relay_dx")
            if p("relay_y0") - 0.25 - p("rly_t") < p("ctl_y0") + p("ctl_d") + 1:
                errors.append("the relay stands under the control panel: increase relay_y0")
            if p("lens_z") + 1.2 + p("relay_lift") + p("relay_h") > p("deck_top_z") - 3:
                errors.append("the relay is too tall for the deck: raise deck_h")
            if not relay4 and p("relay_hole_pitch") + p("relay_hole_d") > p("relay_w") - 1:
                errors.append("relay_hole_pitch does not fit on the relay board")
            if p("deck_sound") == 1 and p("snd_x") - p("buzzer_d") / 2 - 1.6 < p("relay_x0") + p("relay_w") + 2 and \
                    p("lens_z") + 1.2 + p("relay_lift") + p("relay_h") > p("deck_top_z") - 8.5 - 1:  # the buzzer: 8.5 mm under the top
                errors.append("the buzzer hangs over the relay: reduce sound_x")
            if p("led_cable") == 1 and (p("led_hy") - p("cable_d") / 2 < p("relay_y0") + p("rly_pl") + p("rly_t") + 1):
                errors.append("the hole of the LED wires is under the relay mount: increase relay_y0 or reduce relay_l")
    # sled switch
    if int(round(p("sled_switch"))):
        if p("reed_w") > 3.0:
            errors.append("reed_w over 3 mm: the end of the reed pocket would not print without support")
        if p("reed_depth") > p("wall_t") - 2:
            errors.append("reed_depth leaves less than 2 mm of wall behind the reed switch (light)")
        if p("wire_depth") > p("rib_e") - p("clr") - 0.8:
            errors.append("wire_depth too deep: the wire groove would open the groove of the hat rib")
        if p("mag_t") + 0.2 > p("floor_t") - 0.6:
            errors.append("magnet too thick for the sled floor: use a thinner magnet or raise floor_t")
        if p("sw_x") - p("mag_d") / 2 < p("floor_x0") + 2 or p("sw_x") + p("mag_d") / 2 > p("floor_x0") + p("floor_w") - 2:
            errors.append("the sled switch is too close to a side wall: reduce sw_off")
        if abs(p("sw_x") - p("cx")) < p("cable_d") / 2 + p("reed_w") / 2 + 1.5:
            errors.append("the wire groove of the sled switch crosses the cable hole of the hat: change sw_off")
        if p("reed_z0") + p("reed_l") > p("body_h") - p("rib_h") - 10:
            errors.append("reed pocket too long for the hood")
    if errors:
        die("design check failed:\n  - " + "\n  - ".join(errors))

    h = p("lens_height")
    fov_x = 2 * h * math.tan(math.radians(p("cam_fov_long") / 2))
    fov_y = 2 * h * math.tan(math.radians(p("cam_fov_short") / 2))
    print("Optics: lens at %.0f mm; field of view at the plate %.0f (X) x %.0f (Y) mm" % (h, fov_x, fov_y))
    print("Optics: content block %.0f x %.0f mm -> margins %.0f%% (X) / %.0f%% (Y)" % (
        p("content_x"), p("content_y"),
        100 * (fov_x / p("content_x") - 1), 100 * (fov_y / p("content_y") - 1)))
    if fov_x < p("content_x") * 1.1 or fov_y < p("content_y") * 1.1:
        print("WARNING: camera field of view is tight, raise lens_height or shrink the content")
    d_top = h - (p("vial_h") - p("vial_depth"))
    print("Optics: lens to vial top %.0f mm (closest focus %.0f mm)" % (d_top, p("min_focus")))
    d_top2 = h - (p("vial2_h") - p("vial_depth") - p("vial2_step"))
    print("Optics: lens to the top of the second vial %.0f mm" % d_top2)
    if d_top < p("min_focus"):
        print("WARNING: vial top is closer than the closest focus distance, raise lens_height")
    print("Optics: vial on the camera axis; witness patches %.0f mm away, seen at about %.0f deg" % (
        p("wit_dy"), math.degrees(math.atan2(p("wit_dy"), h))))
    print("Door: doorway %.0f mm wide x %.1f mm high; vial top at %.1f mm -> %.1f mm of clearance" % (
        p("inner_x"), p("door_z"), p("door_z") - p("door_clr"), p("door_clr")))


def export_all(doc, parts, outdir):
    import MeshPart
    os.makedirs(os.path.join(outdir, "step"), exist_ok=True)
    os.makedirs(os.path.join(outdir, "stl"), exist_ok=True)
    for key, obj in parts.items():
        shp = obj.Shape.copy()
        bb = shp.BoundBox
        shp.translate(App.Vector(-bb.XMin, -bb.YMin, -bb.ZMin))
        base = PART_FILES[key]
        shp.exportStep(os.path.join(outdir, "step", base + ".step"))
        if key in PRINT_FLIPPED or key in PRINT_ON_BACK:
            # STL in print orientation: upside down, or lying on its back face
            shp.rotate(App.Vector(0, 0, 0), App.Vector(1, 0, 0), 180 if key in PRINT_FLIPPED else -90)
            fb = shp.BoundBox
            shp.translate(App.Vector(-fb.XMin, -fb.YMin, -fb.ZMin))
        mesh = MeshPart.meshFromShape(
            Shape=shp, LinearDeflection=0.03, AngularDeflection=math.radians(8))
        mesh.write(os.path.join(outdir, "stl", base + ".stl"))
        print("  %-28s %6.1f x %6.1f x %6.1f mm   %8.1f cm3%s" % (
            base, bb.XLength, bb.YLength, bb.ZLength, shp.Volume / 1000.0,
            "   (STL upside down)" if key in PRINT_FLIPPED else "   (STL on its back)" if key in PRINT_ON_BACK else ""))
    # the three plates occupy the same place: the assembly shows the vial plate only
    Part.export([o for k, o in parts.items() if k not in ("PlateRedSea", "PlateColombo")],
                os.path.join(outdir, "step", "assembly.step"))


PANEL_NAMES = {0: "noscreen", 1: "oled096", 2: "oled091", 3: "oled130"}


def export_panel_presets(outdir, overrides):
    """Every control panel: each screen with 0 to 3 buttons, ready to print.
    The panel of the model itself (deck_screen, deck_buttons) is one of them."""
    import MeshPart
    folder = os.path.join(outdir, "stl", "panels")
    os.makedirs(folder, exist_ok=True)
    kind = "round" if option(overrides, "deck_button_type") == 2 else "mx"
    count = 0
    for screen, name in PANEL_NAMES.items():
        # 0 to 3 buttons of the kind of the model (round or keyboard switches), then the knob
        for buttons in range(5):
            doc = App.newDocument("Panel")
            knob = buttons == 4
            ov = dict(overrides, deck_screen=screen, deck_buttons=0 if knob else buttons,
                      deck_button_type=3 if knob else (2 if kind == "round" else 1))
            psh = make_sheet(doc, ov)
            panel = build_panel(Builder(doc), ov)
            doc.recompute()
            doc.recompute()
            wrong = panel_errors(lambda n: param(psh, n), screen, 0 if knob else buttons, option(ov, "deck_leds"), knob)
            if wrong:
                die("panel preset %s with %d buttons: %s" % (name, buttons, "; ".join(wrong)))
            shp = panel.Shape.copy()
            if not shp.isValid() or len(shp.Solids) != 1:
                die("panel preset %s with %d buttons is not a single valid solid" % (name, buttons))
            # print orientation: the visible face on the bed
            shp.rotate(App.Vector(0, 0, 0), App.Vector(1, 0, 0), 180)
            bb = shp.BoundBox
            shp.translate(App.Vector(-bb.XMin, -bb.YMin, -bb.ZMin))
            base = "panel_%s_knob" % name if knob else "panel_%s_%dbtn%s" % (name, buttons, "_" + kind if buttons else "")
            count += 1
            MeshPart.meshFromShape(Shape=shp, LinearDeflection=0.03, AngularDeflection=math.radians(8)).write(
                os.path.join(folder, base + ".stl"))
            App.closeDocument(doc.Name)
    print("  %d control panels in exports/stl/panels (each screen, 0 to 3 buttons or the knob)" % count)


def main():
    out = os.environ.get("CHAMBER_OUT")
    if not out:
        try:
            out = os.path.dirname(os.path.abspath(__file__))
        except NameError:
            out = os.getcwd()
    overrides = {}
    for tok in filter(None, os.environ.get("CHAMBER_PARAMS", "").split(",")):
        k, v = tok.split("=")
        overrides[k.strip()] = float(v)

    App.ParamGet("User parameter:BaseApp/Preferences/Document").SetBool("CreateBackupFiles", False)
    doc = App.newDocument("ReefColorimeterChamber")
    unknown = [k for k in overrides if k not in ALIASES or k in {d[0] for d in DERIVED}]
    if unknown:
        die("Unknown or derived parameter: %s" % ", ".join(unknown))
    sh, parts = build_model(doc, overrides)
    refresh(doc)

    check_design(sh)
    bad = [o.Name for o in doc.Objects if "Invalid" in o.State or "Error" in o.State]
    if bad:
        die("recompute errors in %s" % bad)
    for key, obj in parts.items():
        if not obj.Shape.isValid() or len(obj.Shape.Solids) != 1:
            die("part %s is not a single valid solid" % key)

    os.makedirs(out, exist_ok=True)
    fcstd = os.path.join(out, "reef_colorimeter_chamber.FCStd")
    style_for_gui(doc, parts)
    doc.saveAs(fcstd)
    print("Saved", fcstd)
    print("Parts (size in assembled orientation):")
    export_all(doc, parts, os.path.join(out, "exports"))
    if not App.GuiUp:
        export_panel_presets(os.path.join(out, "exports"), overrides)


main()
