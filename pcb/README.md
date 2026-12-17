# Power board

A carrier board that plugs on the pins of the Freenove ESP32-S3-WROOM CAM, in
the top deck, and gathers what the build otherwise spreads on the lid: charger,
5 V step-up, switch of the light, driver of the buzzer, divider of the battery
level. In the CAD model it is `deck_power` = 2: the board stands on four posts
of the part `17_pcb_socle`, glued around the board holder.

**Through-hole parts only**, to solder with an ordinary iron. The charger and
the step-up are the usual small modules (TP4056 USB-C and MT3608), laid flat
on the board in their outlines and joined by short wires.

> **Not made yet, not routed yet.** The schematic, the placement of the parts
> and the connections are done and checked by script (below); the tracks are
> not drawn. Route the board in EasyEDA (Route > Auto Router) or in KiCad
> before ordering it. No board has been made or tried.

![Top of the board, parts placed, not routed](../docs/img/power-board-pcb.png)

## Files

```
generate_pcb.py                      the source: parts, connections, placement (edit this, not the KiCad files)
reef_colorimeter_power.kicad_pro     KiCad 7 project
reef_colorimeter_power.kicad_sch     schematic
reef_colorimeter_power.kicad_pcb     board: outline, parts in place, ground planes, connections (ratsnest)
fabrication/..._bom.csv              bill of materials
img/                                 schematic and board as SVG
```

All symbols and footprints come from the standard KiCad libraries: the
project needs no library of its own (the former `reef_colorimeter.kicad_sym`
and `sym-lib-table` are gone).

To regenerate (KiCad 7 with its Python module, and `pip install kiutils`):

```
python3 pcb/generate_pcb.py
```

Once the board is routed in KiCad, the same script can write the Gerber and
drill files: it writes them only for a routed board.

## Open it in EasyEDA

EasyEDA Pro imports KiCad projects: *File > Import > KiCad*, then select the
`.kicad_pro`, `.kicad_sch` and `.kicad_pcb` files together. The footprints are
inside the board file and the symbols inside the schematic, nothing else is
needed. The import itself has not been tried here: check after it that the
two rows of female headers are still on the bottom side.

Then:

1. **Route**: Route > Auto Router, two layers. Give the power nets (`VBUS`,
   `VBAT`, `VSYS`, `+5V`, `ESP_5V`, `LED_K`, `BUZ_K`) 1 mm tracks and the
   others 0.4 mm.
2. **Ground planes**: rebuild the copper areas on both layers (net `GND`).
3. Order the bare board: every part is soldered by hand.

## What is on it

| Block | Parts | Notes |
|---|---|---|
| USB input | `J1` (JST PH 2 pins) | the two wires of the USB-C panel socket |
| Charger | TP4056 USB-C module, on `P1` (IN+ IN−) and `P2` (OUT+ OUT−) | take the module **with protection** (6 pins: IN, B, OUT); the cell is soldered on its B+ B−; its own USB-C port is left unused |
| Power path | `D3`, `D7` 1N5819, `C3` 10 µF | with USB, the board runs from USB and the cell charges; without, from the cell |
| 5 V | MT3608 module, on `P3` (VIN+ VIN−) and `P4` (VOUT+ VOUT−), `C4` 10 µF | **set its trimmer to 5.1 V before wiring it** (no load, a voltmeter on VOUT) |
| 5 V of the camera board | `D5` 1N5819 | so that a USB cable on the camera board cannot feed the step-up backwards |
| Light | `J3` (JST PH 2 pins), `Q2` IRLZ44N lying flat, `R7` 100 Ω, `R8` 100 kΩ | on GPIO14; the `light` package, not `light-relay` |
| Buzzer | `BZ1` on the board, `Q3` PN2222A, `R9` 1 kΩ, `R10` 10 kΩ, `D6` 1N4148 | a magnetic 12085 buzzer (12 mm, 8.5 mm high, pins 7.6 mm apart) on 5 V, + on the square pad; on GPIO3. The top deck has its sound holes right above it |
| Battery level | `R11` `R12` 100 kΩ, `C6` 100 nF | on GPIO2 |
| Control panel | `J5` (9 pins, right angle) | 5V, 3V3, GND, SDA (21), SCL (47), buttons A (1), B (41), C (42), state LED (48) |
| Camera board | `J6` `J7` (2 x 20 female headers, bottom side) | 25.4 mm apart |

Resistors: 1/4 W, 6.3 mm body, 7.62 mm pitch. Capacitors: ceramic discs, 5 mm
pitch, 16 V or more. The square pad of each pair `P1`–`P4` is the + side; the
silkscreen names each hole.

The sled switch shares GPIO42 with button C (as in the firmware): wire it on
`J5` pin 8.

## Assembly

1. Solder the low parts first (resistors, diodes, discs, `Q3`), then `Q2`
   (bend its legs at 90°, tab on the board), the buzzer, the connectors, and last the two
   female headers **on the bottom side**.
2. Lay the two modules in their outlines with a square of double-sided foam
   tape, components up, and join each pad pair to the module with short
   wires (or pins of a cut header). Keep the TP4056 module's USB-C port free:
   it is not used, the board takes its USB from `J1`.
3. Solder the cell on B+ B− of the charger module (red to B+).
4. Before plugging the camera board: USB on the panel socket, check 5.0 to
   5.1 V between pins 1 and 3 of `J5`, and the cell voltage on `P2`.

## Good to know

- The diode path costs about 0.3 V: from a 3.7 V cell the step-up sees
  3.4 V, from USB 4.7 V. The MT3608 takes both.
- The light switch is low side: the + of the LED strip is on `+5V` all the
  time, `Q2` switches its − side.
- No board-level protection of the cell: the protection is that of the
  charger module (DW01 + 8205A). Do not use the bare 4-pin TP4056 module.

## Check before ordering

- **The pinout of your camera board.** The headers follow the Freenove
  FNK0085 pinout: on the left row seen from above (camera down, USB to the
  back), from the antenna end: `3V3 RST 4 5 6 7 15 16 17 18 8 3 46 9 10 11 12
  13 14 5V`; on the right row: `GND TX RX 1 2 42 41 40 39 38 37 36 35 0 45 48 47
  21 20 19`. Compare with the silkscreen of yours: a clone may differ.
- **The position of the rows**: 25.4 mm apart, the first pin 1.32 mm from the
  antenna end of the board. Measure yours.
- **The size of your modules**: the outlines are for a TP4056 USB-C module of
  17.5 x 29 mm and an MT3608 module of 17 x 36.5 mm. A bigger one may hide
  holes; the wires leave some freedom.
- **The pins of your buzzer**: 7.6 mm apart (the usual 12085); some are
  6.5 mm. With the deck on, the buzzer is about 2 mm under the sound holes.
- **The height of the female headers** (`hdr_h` in the CAD model, 8.5 mm): it
  sets the height of the posts of the socle.

## Checks done

- The connections of the board are the same as those of the schematic (every
  pad, by script against the netlist exported by KiCad), and the same as the
  table of parts in `generate_pcb.py`.
- No surface-mount pad on the board.
- The two rows of headers fall on the pins of the camera board (pad 1 at the
  antenna end of each row).
- KiCad design rules: no clearance, hole or courtyard error; what remains is
  the unrouted connections and silkscreen warnings (text over pads, and the
  connectors that stick out of the board edge).
- The CAD model with `deck_power` = 2 passes `validate_chamber.py`: the board
  (88 x 66 mm, now reaching over the battery) rests on its posts and on the pin
  strips, and touches nothing.

Not done: no electrical rules check (KiCad 7 has no command line for it), no
routing, no simulation, no board made.
