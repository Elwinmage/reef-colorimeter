# Reef colorimeter: the printed parts

3D-printable **analysis chamber** for reading colorimetric aquarium test vials with a
**fixed ESP32-S3 camera** under always-identical lighting.

A test vial stands upright in a round recess on a white plate, directly under the
camera, with a grey witness patch on each side. A diffused LED ceiling lights it, and
the camera, fixed on the lid, looks straight down through a small hole. Same light,
same distance, same geometry on every shot.

The box is made of two halves that slide into each other on the table:

- the **hood**: four walls without a floor, carrying the light and the camera;
- the **sled**: the floor and the lower part of the front wall (the door), in one part.
  The vial is put on the sled while it is pulled out, then the sled is pushed in.

The colour card of each kit is **not** in the daily photo: it is photographed once on
a calibration plate, under the same light, and stored by the device as the reference for
that kit. Each measurement then compares the vial photo with the stored card image.
The grey witness patches seen in every vial photo reveal drift of the light or of the
camera since the calibration.

The model is fully parametric and built with FreeCAD (headless script + editable
`.FCStd` file). The firmware that reads the pictures is in `esphome/`, see the
[guide](../doc/en/guide.md); the parts to buy, with their references, are listed
in its §3.10.

> Status: v0.5, **not printed or optically validated yet**. Geometry, fits, sled
> motion, print overhangs and parametric behaviour are checked by script (see
> *Validation*). Light tightness, light uniformity, focus and the real board
> dimensions have to be confirmed on a real print.

History: v0.1 used a smartphone on top of the box and a lying vial. v0.2 read the vial
standing up with a fixed ESP32-S3 camera. v0.3 and v0.4 used a thin drawer through a
low slot: that was a design error, a 69 mm vial standing on the drawer could not pass
the slot. v0.5 replaces it with the sled (floor + door) and adds a script check that
slides the loaded sled out of the hood.

## Layout

```
cad/
  generate_chamber.py            builds the model, saves the .FCStd and exports STEP/STL
  validate_chamber.py            geometry, motion, overhang and parametric checks
  reef_colorimeter_chamber.FCStd editable model (spreadsheet "Params" drives everything)
  reef_colorimeter_chamber_main_board.FCStd  the same with the main board of pcb/ (deck_power = 2)
  exports/stl/                   STL, one per part, already in print orientation
  exports/step/                  STEP, one per part (assembled orientation) + assembly.step
  exports/stl/panels/            the twenty control panels (each screen, 0 to 3 buttons or the knob)
  exports/power-board/           the parts that differ with the main board of pcb/ (deck_power = 2)
doc/img/sections_default.png    cross-sections, closed and with the sled pulled out
doc/img/joints_default.png      close-up of the three sliding joints
doc/img/top-deck-*.png          the top deck, assembled, exploded and seen from inside
doc/img/sled-switch.png         the sled switch: reed pocket, wire groove, magnet pocket
doc/img/board-holder*.png       the board holder: alone, with the board and its clamp, and cut along the board
```

## Parts

| File | Colour / material | Role |
|------|-------------------|------|
| `01_hood` | black, matte (PLA/PETG) | four walls, no floor, doorway at the bottom of the front wall, groove on top |
| `02_sled` | black, matte | floor + door + pull tab, slides under the hood; rim that locates the white plate |
| `03_plate_vial_white` | white, matte | daily plate: vial recess on the camera axis + two pockets for grey witness patches |
| `04_plate_cal_redsea_white` | white, matte | calibration plate: Red Sea card pocket (110 x 75 mm), card centred on the axis |
| `05_plate_cal_colombo_white` | white, matte | calibration plate: Colombo card pocket (100 x 85 mm) |
| `06_diffuser_natural` | natural/white PLA 0.8 mm, or opal acrylic cut to size | diffuses the LED light, hole for the camera view |
| `07_hat` | black | LED plenum frame + lid + camera tube + rib, in one part |
| `08_board_holder` | black | carries the camera board (Freenove ESP32-S3-WROOM CAM), glued on the lid: seat of the camera, hooks for the antenna end, stops, posts of the clamp |
| `09_top_deck` | any | cover over the electronics: stands on the lid, a skirt around the hat keeps it in place |
| `10_top_panel` | any (a second colour looks good) | control panel screwed on the deck: screen window, button holes, LED hole |
| `11_battery_tray` | any | rim for a flat battery and, behind it, pocket for its charger board, glued on the lid |
| `12_board_clamp` | any | bar screwed on the board holder, over the USB end of the board (two M3 x 8 screws) |
| `13_usb_c_mount` | any | only with `usbc_panel` = 1: wall flush with the back face of the hat, glued on the lid, the USB-C panel socket snaps into it |
| `14_boost_tray` | any | frame of the 5 V step-up board (MT3608, 30 x 17.5 mm), glued on the lid in front of the camera board |
| `15_relay_mount` | any | posts of the relay board of the light, a peg in each of its holes, glued on the lid right of the camera board |
| `16_cable_duct` | any | open channel with retaining tabs, from the charger to the step-up and the relay, glued on the lid |
| `17_pcb_socle` | any | only with the main board of `pcb/` (`deck_power` = 2, in `exports/power-board/`): six posts and their rails, glued around the board holder, and the wall that closes the back under the charging port |

Stack: hood on the table, diffuser sheet on the hood, hat on top (its rib goes into the
groove of the hood, the sheet sits in a seat of the hat), board holder glued on the lid.
The sled lies on the table and slides into the hood from the front, with one white
plate dropped inside its rim.

Default size: 153 x 123 mm footprint (plus an 18 mm pull tab in front), 181 mm high
with the hat (192 mm with the board holder, 220 mm with the top deck). The tallest
print is the hood, 163 mm.
Fits a 220 mm bed.

### Printing

The STL files are already in print orientation. No part needs supports for its flat
faces (checked by script, see *Validation*).

- `01_hood`: **upside down**, top face on the bed. Because the hood has no floor, the
  doorway is simply open at the top of the print: no bridge. The only overhangs are the
  roof of the 2.1 mm groove, in the first layers, and the end of the reed switch pocket
  (a 2.8 mm bridge).
- `07_hat`: **upside down**, lid on the bed: frame walls, camera tube and rib grow
  upwards. The LED strip is glued inside while the hat lies like that. The 6 mm cable
  hole is a small round overhang. The face on the bed carries the outlines of the
  board holder and of the battery tray (grooves of 0.8 x 0.5 mm) and the two blind
  holes of the locating pins: all of them print in the first layers.
- `02_sled`: floor on the bed, the door rises vertically (93.5 mm high, 3 to 6 mm thick).
  The magnet pocket is a round hole of 10 mm in the first layers, bridged over.
- `09_top_deck`, `10_top_panel` and `12_board_clamp`: **upside down**, the visible face on the bed.
- `13_usb_c_mount` (with `usbc_panel` = 1): **on its back**, the wall flat on the bed:
  the hole of the socket is then vertical, not a bridge.
- Plates, diffuser, board holder, battery tray, step-up frame, relay tray, cable duct and
  socle: flat. The two hooks of the board holder are overhangs of 1.4 mm, the tabs of the
  cable duct of 0.7 mm.

### Hood and sled

- The sled slides along the table, front to back. The doorway is the full width of the
  cavity and 87.5 mm high: 10 mm more than the top of the vial standing in its recess
  (`door_clr`). Above the doorway the front wall is fixed, so the hat and the diffuser
  rest on four sides.
- Three joints keep the light out, each with two bends (see `joints_default.png`):
  - the sled floor goes 2.75 mm under the inner half of the side and back walls;
  - the door flange sits in a recess of the hood front face and covers the side wall
    ends over 3.75 mm, then a plug fills the wall thickness;
  - the same flange covers the fixed wall above the doorway over 6 mm.
- The door flange landing in its recess is the end stop: the sled is home when the
  door is flush with the front face. There is no latch.
- The table closes the bottom: use the box on a flat, opaque surface.
- Pull the sled by the tab in front of the door (a finger behind its lip) while holding
  the hood. The hood can also be lifted off: the sled is not held vertically, so the
  box cannot be carried as one block.
- Slide gently: the vial only stands in a 2.5 mm deep recess (`vial_depth`).

### Sled switch

![Sled switch](../doc/img/sled-switch.png)

*Seen from behind and from below. 1: the reed switch in its pocket. 2: the
groove of its wires. 3: the magnet under the sled floor.*

The device can know that the sled is closed (see the guide, *Options*): a
glass reed switch in the back wall of the hood (2 x 14 mm, normally open, 10-15
AT: an MKA-14103 or a Littelfuse FLEX-14-10-15), closed by a magnet in the
sled.

- **Reed pocket**: a slot 2.8 mm wide, 20 mm high and 3.6 mm deep, cut in the
  back wall from the outside, just above the floor of the sled. It is closed
  on the chamber side: 2.4 mm of wall stay behind the switch, no light comes
  in. The reed stands in the middle of it: 3 mm are left at each end of the
  glass for its leads, cut short, and their solder joints. The wire of the
  lower lead comes back up over the glass.
- **Wire groove**: 2.8 mm wide and 1.1 mm deep, from the pocket to the top of
  the hood, then over the whole height of the hat. The two wires pass under
  the skirt of the deck and come out on the lid.
- **Magnet pocket**: a blind round pocket under the sled floor, at its back
  edge, for a neodymium disc of 10 x 2 mm, glued in. With the sled home the
  magnet lies 7 mm in front of the reed switch and 3.5 mm under the bottom of
  its pocket, its axis along the reed.

`sled_switch` = 0 builds the hood, the hat and the sled without them (option
read when the script is run). The sizes are cells of the spreadsheet:

| Parameter | Default | Meaning |
|-----------|---------|---------|
| `reed_l`, `reed_w`, `reed_depth` | 20, 2.8, 3.6 mm | reed pocket: height, width, depth in the wall (a 2 x 14 mm glass reed) |
| `wire_depth` | 1.1 mm | depth of the wire groove |
| `mag_d`, `mag_t`, `mag_edge` | 10, 2, 1 mm | magnet diameter and thickness, floor left behind it |
| `sw_off` | 20 mm | distance of the whole from the camera axis, along the back wall |

The script refuses a pocket wider than 3 mm (its end is bridged when printed),
a pocket that leaves less than 2 mm of wall, and a magnet too thick for the
floor. Nothing of this was tried with real parts: check that the switch closes
(multimeter) before gluing the magnet.

### Engraving of the calibration plates

Each calibration plate has the name of its kit (RED SEA, COLOMBO) and a
pictogram (a seahorse, a fish) engraved 0.6 mm deep in the floor of its card
pocket, hidden under the card, so the plates cannot be mixed up. The
pictograms are simple original drawings made for this project
(`cad/pictograms/*.json`: outlines and holes); the font is DejaVu Sans Bold,
bundled in `cad/fonts/` (free licence, `DejaVu-LICENSE.txt`).

Your own outline can replace a pictogram: a flat 2D drawing exported as STL,
placed in `cad/logos/redsea.stl` or `cad/logos/colombo.stl`, or given with
`CHAMBER_LOGO_REDSEA=/path/file.stl` (`CHAMBER_LOGO_COLOMBO`). It is scaled to
fit the pocket and kept clear of the finger notch. `cad/logos/` is ignored by
git: use only drawings you have the right to use. Run the script again after
adding one.

`engrave_d` (depth) follows the spreadsheet; the letter height (`text_h`) and
the pictograms are applied when the script runs.

### White plates

- The three plates are interchangeable: they drop inside the rim of the sled and put
  their centre on the camera axis. They stick out 4 mm above the rim, pinch them by
  the sides to take them out.
- Witness patches: glue a piece of matte neutral grey card (about 18 % grey, 20 x 20 mm,
  thin) in each of the two pockets of the vial plate.

## Top deck: screen, buttons, sound, battery

![Top deck, exploded](../doc/img/top-deck-exploded.png)
![Top deck, top removed](../doc/img/top-deck-inside.png)

The top deck is optional: without it the board simply lies in its holder on
the lid. With it the device works alone (see the guide): it carries the
screen, the buttons, the state LED, the buzzer or speaker, and hides the
battery.

- **Deck** (`09_top_deck`): a cover 41 mm high. Four corner blocks stand on
  the lid, a 5 mm skirt goes down around the hat: it is simply put on, nothing
  to glue. The back wall has a notch for the USB cable of the board, and one,
  open at the bottom, for the socket of the charger board, which is the port
  of the device (or for the flange of the USB-C panel socket, with
  `usbc_panel` = 1 or `deck_power` = 2). A ring under the top
  holds the buzzer (or the speaker) behind its sound holes, 20 mm from the
  right face (`sound_x`).
- **Control panel** (`10_top_panel`): a plate of 124 x 50 mm that lies on the
  deck, over an opening, held by four M3 x 8 self-tapping screws. The 0.96"
  screen board is screwed under its window by its four holes (20 x 22 mm
  apart, `oled096_hole_px` / `oled096_hole_py`) on four posts as high as its
  glass (`scr_glass_t`, 1.5 mm), with M2 x 4 self-tapping screws, so the glass
  rests against the panel; the other screens sit in a small frame (two drops
  of glue hold them). The rotary encoder (`deck_button_type` = 3, default) is
  nutted in a 7.4 mm hole (`enc_d`) where the buttons would be, a ring 1.2 mm
  deep under the panel takes its anti-rotation lug in any orientation
  (`enc_lug_r` 6 mm from the shaft, to check; `enc_lug_depth` = 0 removes it:
  cut the lug off). Keyboard switches snap in their square holes, the LED goes
  in its hole.
  Everything is wired on the panel, on the table, before it is screwed on.
- **Battery tray** (`11_battery_tray`): a rim for a flat battery (a 103450
  LiPo by default), glued on the lid on the left of the board, inside its
  engraved outline. Behind it, a pocket for the charger board (a TP4056 USB-C
  board, 28 to 29 x 17.3 mm), between two walls that run to the back edge of
  the lid; the back wall of the tray is its front stop. The board slides in
  from the back, its socket in front of the notch of the deck. The wires of
  the battery pass through a gap of that wall, the wires to the camera board
  over the right wall of the pocket, lowered at its front end. The battery
  goes in front of the charger, not beside it, because the camera board and
  its USB plugs take the width of the lid there; with `deck_battery` = 2
  (no charger board) the tray stays at the back.

### Power and light on the lid

![Power on the lid, seen from above](../doc/img/power-layout.png)

*Deck removed. 1 USB-C port (the socket of the charger), 2 charger, 3 battery, 4 step-up, 5 relay,
6 cable duct, 7 hole of the LED wires, 8 camera board. Orange: battery side;
red: 5 V; yellow: LED strip; dashed blue: signal of the relay.*

With `deck_power` = 1 (default, needs `deck_battery` = 1) every module has a
part of its own, glued on the lid inside an engraved outline:

- **USB-C port**: with `usbc_panel` = 0 (default) it is the socket of the
  charger board itself (a TP4056 board of 28 x 17.5 mm, measured): the board
  lies in its pocket with its socket against the back edge of the lid, the
  socket sticks out about 0.5 mm past the back face, in a notch of the deck
  open at the bottom (`chg_w` x `chg_h`). Nothing to wire.
- **USB-C panel socket** (`13_usb_c_mount`, `usbc_panel` = 1): a snap-in
  socket with two wires (hole 13.5 x 5.45 mm, flange 17.7 x 9.4 mm, as
  measured: `usbc_*`). The wall of the mount is flush with the back face of
  the hat, 1.6 mm thick for the clips (`usbc_panel_t`); the flange sits in a
  notch of the deck, open at the bottom. It replaces the port of the charger
  board, whose wires go to the `IN+` / `IN-` pads through a notch of its
  pocket.
- **Step-up** (`14_boost_tray`): an open frame for an MT3608 board with a
  USB-C input, 30 x 17.5 mm as measured (`boost_*`; the boards with a
  micro-USB input are 36 x 17), in front of the camera board, under the panel.
  Its input (VIN, the end of its own USB-C socket, unused) goes on the left,
  towards the charger, its output on the right, its trimmer towards the back:
  the screw of the trimmer sticks out about 3 mm, `boost_gap` (4 mm) keeps the
  cable duct away from it.
- **Relay** (`15_relay_mount`), with `relay_holes` = 4 (default): a 1-channel
  board with a JQC3F relay and a hole in each corner, 3 mm above the lid on
  four posts whose pegs enter its holes, on a flat frame; nothing around the
  board, so the `S + -` pins (front) and the screw terminal (back) stay free.
  Its sizes (26 x 34 mm, holes of 3 mm, 3 mm from the edges, 18.5 mm high)
  are **estimated from a photo: measure the board** (`relay_w`, `relay_l`,
  `relay_hole_d`, `relay_hole_edge`, `relay_h`) before printing the mount.
  With `relay_holes` = 2: the slim board with an optocoupler (35.2 x 16.2 x
  19.12 mm, two holes of 1.8 mm, 12 mm apart, 2 mm from the end: set these
  values), on two posts, shoulders along its sides, the end open for the
  wires of the screw terminal.
- **Cable duct** (`16_cable_duct`): one channel of 3.4 x 5 mm inside
  (`duct_*`), from behind the battery, between the tray and the board holder,
  in front of the board holder and up to the relay. Tabs every 15 mm keep the
  wires in.
- **LED wires** (`led_cable` = 1): a 6 mm hole in the lid, inside the LED
  plenum, behind the screw terminal of the relay; `led_cable` = 0 keeps the
  old hole in the back wall of the hat.

With `deck_power` = 2 the main board of [`../pcb/`](../pcb/README.md) takes the
place of the charger, the step-up, the relay and the duct, and carries the
screen and the knob: it plugs on the pins of the camera board and is screwed on
six posts (`17_pcb_socle`). The panel is then a plain plate with a window and
two holes; the deck has a notch for the charging port, filled below it by a wall
of the socle, and no buzzer ring. Everything that depends on the board is in the
`pcb_*` cells, the height of its female headers in `hdr_h`; keep them in step
with `pcb/generate_pcb.py`. The board is made for the default chamber: other
outer sizes do not fit it. The parts that change are written to
`exports/power-board/` with:

```
CHAMBER_OUT=/tmp/power CHAMBER_PARAMS="deck_power=2" freecadcmd cad/generate_chamber.py
```

The model is ready in `reef_colorimeter_chamber_main_board.FCStd` (the
`reef_colorimeter_chamber.FCStd` made by this command). In its tree, `RefPcb` is
the board (a reference shape, not to print), `PcbSocle` the part it is screwed
on, `TopDeck` and `TopPanel` its cover (select them, then
the space bar hides them). Changing the cell
`deck_power` in the other file is not enough: the script adds these parts.

![The model in FreeCAD, with the cover and without](../doc/img/power-board-freecad.png)

![The main board in the case](../doc/img/power-board-case.png)

What the deck carries is chosen with ten options, read **when the script is
run** like `sled_switch` (they add or remove features, a recompute is not
enough):

| Option | Values | Default |
|--------|--------|---------|
| `deck_screen` | 0 none, 1 = 0.96" SSD1306 (128x64), 2 = 0.91" SSD1306 (128x32), 3 = 1.3" SH1106 (128x64) | 1 |
| `deck_buttons` | 0 to 3 | 3 |
| `deck_button_type` | 1 = keyboard switches (Cherry MX style, 14 mm square hole), 2 = round panel-mount push buttons (`rbtn_d`), 3 = one rotary encoder (EC11), `deck_buttons` ignored | 3 |
| `deck_leds` | 0, 1 or 3 holes of 5 mm | 1 |
| `deck_sound` | 0 none, 1 buzzer (12 mm), 2 speaker (28 mm) | 1 |
| `deck_battery` | 0 none, 1 = battery tray, charger pocket and charger port, 2 = battery tray only (a board with its own charger, like the XIAO) | 1 |
| `deck_power` | with `deck_battery` = 1: 0 = the charger's own port in the back wall, 1 = step-up frame, relay mount, cable duct, 2 = socle of the main board, which carries the screen, the knob and the charger | 1 |
| `usbc_panel` | with `deck_power` = 1: 0 = the socket of the charger board is the port, 1 = USB-C panel socket in its mount | 0 |
| `relay_holes` | relay board: 4 = a hole in each corner, 2 = two holes at the end of the control pins (slim board with optocoupler) | 4 |
| `led_cable` | wires of the LED strip: 1 = hole in the lid, into the deck; 0 = hole in the back wall of the hat | 1 |

```
CHAMBER_PARAMS="deck_screen=2,deck_buttons=1,deck_sound=0" freecadcmd cad/generate_chamber.py
```

The sizes (panel, windows, hole pitch, battery `batt_l` / `batt_w`, charger
board `chg_board_l` / `chg_board_w`...) are ordinary cells of the spreadsheet
and follow a recompute. **Measure your screen module before
printing a panel**: the boards of these small screens differ from one maker
to the next (`oled096_pcb_w`, `oled096_pcb_h`, and the position of the lit
area `oled096_win_d`; same names with `oled091` and `oled130`).

Ready to print, in `exports/stl/panels/`: one panel for each screen (none,
0.96", 0.91", 1.3") with 0, 1, 2 or 3 keyboard switches, or with the rotary
encoder (`panel_*_knob.stl`), twenty in all. A
panel prints in a quarter of an hour: the cheap way to try a layout.

Keyboard switches are an easy way to get good buttons: they snap in, a key
cap goes on top, and two wires are soldered on their pins (one to the GPIO,
one to GND). A three-key USB macro pad cannot be used instead: it is a USB
keyboard, and the firmware has no USB keyboard host.

## Optical concept

- The vial **stands upright** in a 31.4 mm recess (vial base 30.6 mm), exactly under the
  camera; a second, narrower vial (27.4 mm, 57 mm high) drops into a 28.2 mm step
  2 mm deeper, on the same axis. The vial plate is 8 mm thick for that, and is seen from above through its opening. The white plate is the background.
  Always fill the vial to the same level.
- Light comes only from the LED plenum through the diffuser. Nothing shines directly
  on the vial, which limits specular reflections.
- The camera lens is `lens_height` (default 170 mm) above the plate: about 104 mm above
  the vial top, so a fixed-focus lens can be set once and an autofocus module stays at
  its closest focus distance. The field of view then covers the whole content with
  margin, and a whole card for the calibration.
- The two grey witness patches (one on each side of the vial, 34 mm from the axis)
  are in every vial photo. Comparing them with their values at calibration time tells
  the device how much the light or the camera drifted, and gives a hint about light
  uniformity (difference between the two patches).

### Calibration workflow (done on the page of the device, see the guide)

1. Put the calibration plate of the kit on the sled, with its card in the pocket, and
   slide the sled in.
2. Photograph it with locked exposure and white balance, and store the image.
3. Swap for the vial plate, photograph it empty once to store the witness patch values,
   then put the vial, photograph, and compare with the stored card and witness values.
4. Repeat steps 1 to 3 about once a year, or when the LED strip, the camera or the card
   changes, or when the witness check reports a drift that is too large.

The card is read as a printed reflective surface and the vial as a coloured liquid column
over a white background: the colours are comparable but not physically identical. The
app should therefore interpolate between swatches and, later, calibrate with known
standards.

Recommended finishing (not modelled):
- Line the inside of the plenum (frame walls and lid underside) with matte white tape.
- Stick matte white self-adhesive film on the plates if the printed white is shiny.
- Black tape over a joint if you see a light leak. Cable: fill the hole around it.

## Lighting

- 5 V COB LED strip, 8 mm wide, CRI >= 90, neutral white (4000 to 5000 K): **four
  pieces of about 50 mm**, cut at the marks of the strip.
- Glue one in the middle of each **inner wall of the light frame** and join them in
  parallel with thin wires along the walls. Going all around (about 505 mm) is not
  needed and costs current: for a strip of 8 W per metre, about 0.8 A against 0.3 A
  for the four pieces.
- No addressable RGB LEDs (WS2812) here: their white is three narrow bands, which
  spoils the comparison between a liquid and a printed card, and their dimming
  flickers.
- Switch it from ESPHome and let it warm up a minute before shooting so the output is
  stable. Prefer DC dimming; PWM can create banding with a rolling-shutter sensor.
- The wires go up through a 6 mm hole in the lid, into the deck, behind the relay
  (`led_cable` = 1), or out through a hole in the back wall of the hat (`led_cable` = 0).
  Close the hole around the wires (a dab of black silicone or hot glue): light must not
  come in through it.

## Camera board and its holder

![Board holder](../doc/img/board-holder.png)

*Left, the holder on the lid; right, the board in place. 1 hooks of the antenna
end, 2 pocket and seat of the camera, 3 faces the shield and the USB sockets rest
on, 4 front stops, 5 back stops, 6 posts of the clamp, 7 locating pins, 8 clamp.*

![Board holder, cut along the board](../doc/img/board-holder-section.png)

*Cut along the board, antenna end on the left. 1 hook, 2 camera on its seat,
3 lens in the hole of the lid, 4 shield of the module on its face, 5 USB socket on
its face, 6 lip of the clamp on the back of the board, 7 locating pin. The large
green rectangle behind is a row of pins.*

The holder is drawn for the **Freenove ESP32-S3-WROOM CAM** (FNK0085, board v1.1),
from sizes measured on one board: 50.9 x 28.15 mm, the antenna of the module
sticking out 6.7 mm at one end, two USB-C sockets at the other, pin strips soldered
on the back along both long sides, and a camera that is **loose at the end of its
ribbon**, lying on the shield of the module. There is no holder for the XIAO
ESP32S3 Sense yet.

The board lies **camera down, pins up, USB sockets towards the back**:

- the shield of the module and the two USB sockets (both 3.2 mm high) rest on two
  raised faces of the holder; the solder of the pins touches nothing;
- the camera hangs in a pocket. The floor of the pocket is the seat of its square
  base; the lens goes through it, then into the 12.5 mm hole of the lid. The
  pocket, not the board, puts the lens on the axis: it is snug on three sides and
  1.8 mm longer towards the USB end (`cam_lead`), because the camera swings in from
  there when the board is folded down;
- the antenna end slides under two hooks, one over each edge of the antenna: no
  plastic over the antenna itself, no screw near it, nothing in the way of the
  memory card. The board is then folded down between two front stops and two back
  stops; the back stops stand beside the USB plugs;
- the clamp (`12_board_clamp`) is screwed on two posts with M3 x 8 self-tapping
  screws. Its lip presses on the back of the board, on the last 1.3 mm before the
  USB edge (`clamp_lip`: the solder of the USB sockets starts just after), between
  the two pin strips; its bar passes over the USB plugs. It is a
  toe clamp: the lip touches the board 0.5 mm before the feet touch the posts and
  the screws do the rest, so it holds whatever the exact thickness of the board;
- every pin stays free, and the wires can stay plugged when the board is taken out.
  The BOOT and RST buttons and the LEDs of the board are on its camera side: once
  mounted they are underneath, out of reach.

**Placing the holder on the lid.** Its outline is engraved in the lid (a groove of
0.8 x 0.5 mm: `mark_w`, `mark_d`; the battery tray has one too), and two blind holes
of 2 mm in the lid match two holes of the holder: two bits of 1.75 mm filament,
6 mm long, keep it in place while the glue sets (`pin_d`, `pin_depth`). A recess of
the whole footprint was not used: the hat is printed lid down, the floor of a wide
recess would be a rough bridge, and the holder needs a flat seat to keep the camera
square to the plate.

**Heights above the lid.** The faces the board rests on are at 3.8 mm (`hold_h`),
the camera side of the board at 7.0 mm, the tips of the pins at about 17 mm; a wire
plugged on a pin needs about 30 mm (`deck_h` is 34). The lens ends about 2 mm
inside the lid, the body of a USB plug passes 1.6 mm above it. The lens plane is
still taken as the top of the lid for `lens_height`.

**Measure before printing**, above all the first two:

| Parameter | Default | What it is |
|-----------|---------|------------|
| `cam_sq_h` | 2.5 mm | height of the square base of the camera. **Estimated from a photo.** The seat is `cam_play` (0.3 mm) lower than the base of a camera lying against the shield: a taller base lifts the board off its face, a lower one leaves the camera more play |
| `comp_h` | 3.2 mm | height of the shield and of the USB sockets over the board. Lay the board on a table, camera aside: both must touch it |
| `cam_sq`, `cam_h`, `cam_barrel_d` | 8.1, 6.0, 7.6 mm | camera: side of its base, total height, widest round part (the hole of the seat is 0.6 mm wider: the base rests on its four corners) |
| `board_l`, `board_w`, `board_t` | 50.9, 28.15, 1.6 mm | the board, without the antenna |
| `ant_w`, `ant_l` | 18, 6.7 mm | the antenna end of the module |
| `lens_a`, `lens_b` | 11.85, 14.075 mm | lens centre from the antenna end of the board and from its -X edge |
| `shield_w`, `flex_w` | 15.9, 6 mm | width of the shield, width of the ribbon of the camera |
| `usb_pitch`, `usb_w`, `usb_l`, `usb_out`, `plug_w` | 11.3, 9, 6.5, 1.2, 13 mm | the two USB sockets, and the widest plug the back stops let through |
| `hold_clr`, `hook_reach`, `clamp_lip` | 0.35, 1.4, 1.3 mm | clearance at the stops, reach of the hooks over the antenna, reach of the lip of the clamp on the board |
| `lens_hole_d` | 12.5 mm | hole in the lid under the camera |
| `cam_fov_long`, `cam_fov_short` | 53 / 42 degrees | field of view of the sensor (roughly a standard OV2640); the long image side runs along X |

A camera left loose is held by its pocket on three sides and by the shield above
it; towards the USB end it keeps the 1.8 mm of `cam_lead`. A piece of thin
double-sided tape between the camera and the shield takes that play away: stick it
at the first assembly, with the camera in its pocket, so that it sets in the right
place.

The board and its camera are drawn in the FreeCAD file (`RefBoard`, `RefCamera`),
in place, to see how they sit and to check the holder by script. They are not
printed and not exported.

## Editing the model

Open `cad/reef_colorimeter_chamber.FCStd` in FreeCAD and edit the cells of the
spreadsheet **Params** (blue cells are inputs, grey cells are derived formulas).
Shapes follow after a recompute (Ctrl+R). Only the final parts are shown;
the primitives and boolean steps they are built from stay hidden in the tree.

The file was saved by FreeCAD 26.3. If your FreeCAD opens it empty or with
missing objects (older version), rebuild it in your own FreeCAD: **Macro >
Macros... > `cad/generate_chamber.py` > Execute**. The script builds the model
in the window, hides the intermediate objects, colours the parts and saves
`cad/reef_colorimeter_chamber.FCStd` (plus the STEP / STL exports) next to it.

Main inputs:

| Parameter | Default | Meaning |
|-----------|---------|---------|
| `vial_d`, `vial_top_d`, `vial_h` | 30.6, 32, 69 mm | vial base diameter, top diameter, height |
| `vial_depth` | 2.5 mm | depth of the vial recess |
| `vial2_d`, `vial2_h`, `vial2_step` | 27.4, 57, 2 mm | second vial type: narrower recess, same centre, 2 mm deeper |
| `rs_w`, `rs_h`, `co_w`, `co_h` | 110 x 75, 100 x 85 mm | Red Sea and Colombo card sizes (one calibration plate each) |
| `wit_w`, `wit_h`, `wit_gap`, `wit_depth` | 20, 20, 8, 0.8 mm | grey witness pockets: size, gap to the vial, depth |
| `lens_height` | 170 mm | plate top to camera lens |
| `min_focus` | 100 mm | closest focus distance of the lens, used for a warning |
| `pad_x`, `pad_y` | 15, 12 mm | free margins around the content |
| `door_clr` | 10 mm | free height between the vial top and the top of the doorway |
| `floor_lap` | 3 mm | sled floor overlap under the walls |
| `panel_t`, `panel_m`, `panel_sh` | 3, 6, 2 mm | door flange thickness, overlap above the doorway, shoulder kept on the side walls |
| `tab_w`, `tab_len`, `tab_lip` | 50, 18, 5 mm | pull tab |
| `strip_w` | 8 mm | LED strip width |
| `board_*`, `cam_*`, `usb_*`, `lens_*`... | see *Camera board and its holder* | the camera board and its holder |

Expressions reference spreadsheet **cell addresses** (for example `Params.B7`) on
purpose: in testing, references through aliases did not make dependent objects
recompute after an edit.

Regenerate everything from the command line (tested with `freecadcmd` 26.3):

```
freecadcmd cad/generate_chamber.py
CHAMBER_PARAMS="vial_d=32,lens_height=180" CHAMBER_OUT=/tmp/variant freecadcmd cad/generate_chamber.py
```

The script refuses impossible layouts (witness gap too small, board holder outside the
lid, deck too low for the wires of the board, battery and charger that do not fit one
behind the other, doorway too tall for the hood, joint overlaps too small) and prints a
report:
field of view at the plate versus size of the content, distance from the lens to the
vial top, doorway size and clearance above the vial.

## Validation

```
freecadcmd cad/validate_chamber.py
```

Takes about a quarter of an hour (its lines appear as it goes). It checks that:

- every part is a single valid solid, no two parts overlap (the three plates share the
  same place and are only checked against the other parts), and the stack is closed;
- the lens hole is open on the camera axis, the hood has no floor, the plates are
  centred on the axis, the vial plate has its two witness pockets;
- **the loaded sled moves**: the sled, the vial plate and a vial standing in its recess
  are pulled out step by step over the whole depth of the box without touching the
  hood, the diffuser or the hat; the calibration plates too. The sled must also be
  blocked when pushed further in, sideways or upwards;
- **flat overhangs**: in print orientation, every flat face looking down away from the
  bed stays within 1.5 mm of an edge that has material under it (default result:
  1.4 mm, the hooks of the board holder). The flat top of a closed pocket,
  held all around (the magnet pocket, the holes of the locating pins), is accepted up
  to 12 mm wide. Round holes
  through a wall are not covered by this check;
- **the sled switch**: the reed pocket is open outside and closed behind, the wire
  groove runs without a break to the top of the hat, the magnet pocket is blind and
  ends up under the reed switch;
- **the camera board in its holder**, with the board drawn in the model: the shield
  and the USB sockets rest on the holder, the camera is in its pocket with its seat
  under it and the lens sees through the lid; once clamped the board cannot move 1 mm
  in any direction; a USB plug of 13 x 7.5 mm reaches each socket under the clamp and
  through the notch of the deck; and the board **can be put in**: held at 30 degrees it
  slides until the antenna is under the hooks, then it is folded down in steps without
  touching anything, memory card in its slot, the camera moving with the board (against
  the shield, then on its seat);
- **the power modules**, drawn in the model (`RefUsbC`, `RefBoost`, `RefRelay`, or
  `RefPcb` with `deck_power` = 2): each sits on its part and touches nothing else (deck,
  panel, buzzer ring, board holder...); the USB-C socket is stopped by the wall of its
  mount and its flange clears the deck; the relay board rests on its posts and cannot
  slide off its pegs; the main board rests on its posts and on the pin strips of the
  camera board; the hole of the LED wires goes through the lid and nothing covers it;
- seven parameter variants (bigger vial and taller box, other cards, other board, bigger
  witness, thicker shell, other top deck, other switch and charger) rebuild and pass the same checks after a plain
  recompute.

The options (`sled_switch`, `deck_screen`, `deck_buttons`...) are checked by generating the model
with other values and validating that file:
`CHAMBER_FCSTD=/path/to/file.FCStd freecadcmd cad/validate_chamber.py`.
`CHAMBER_VARIANTS=0` checks the model as it is, without the seven variants (two to
three minutes).

The check of the board holder was tried on a model whose camera pocket was too short
(`cam_lead` = 0.4, which the generator now refuses): it reports the board stopped
15 degrees before it lies flat.

The two new checks were tried on the v0.4 model: the motion check reports the vial
hitting the body after 40 mm, and the overhang check reports the 123 mm bridge of the
old tray slot.

## Known limits / next steps

- Nothing was printed. Fit clearances (0.25 mm) and the sliding feel are untested.
- The board holder follows sizes measured on one Freenove board; the camera (height of
  its square base, diameter of its round part) and the heights of the parts under the
  board were read from photos. Check `cam_sq_h` and `comp_h` on your board before
  printing, and expect to adjust the holder after a first print.
- The USB-C socket and the relay board were drawn from their measured outside sizes;
  the depth of the socket behind its wall, the space its clips need, and the place of
  the holes of the relay board were read from photos. The MT3608 board was not
  measured (36 x 17 mm is its usual size).
- The top deck was drawn from the usual sizes of the modules (screens, switches,
  buzzer, charger board), without the parts in hand: check them against yours, above
  all the screen board and the position of its lit area.
- The sled switch is drawn from the usual size of a glass reed switch; whether the
  magnet closes it where it is has been estimated, not tried.
- Light tightness is only argued from the joint geometry (overlaps and bends), not
  simulated. The table is part of the seal.
- Everything was tested with headless FreeCAD 26.3 (no GUI available): parameter edits
  propagate after a plain recompute there, but the GUI itself was not exercised.
- Field of view is estimated for a standard OV2640: check the real framing on a first
  photo, and set the lens focus once at about 100 mm.
- Light uniformity depends on the diffuser sheet and on the white lining: to be tested.
- The witness patches are in the camera field but their real usefulness (drift
  correction) has to be confirmed with a first set of photos.
- The sled has no latch and is not held vertically (see *Hood and sled*).
- Salifert: the basic measurement is meant to be read from above like the others, with
  its own calibration plate and maybe a second vial plate (not done yet, needs the
  Salifert vial and card sizes). The "HD" side reading is not handled.
- The vial fill level is not modelled; it does not change the geometry.
