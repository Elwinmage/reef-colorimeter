# Main board

One board of 100 x 100 mm that carries everything. The Freenove ESP32-S3 CAM
board plugs **under** it, camera down; the screen, the knob, the charger, the
step-up, the power switch, the light switch and the buzzer are on top.
Through-hole parts, to solder with an ordinary iron.

![The board, assembled](../doc/img/power-board-3d.png)

[**3D view to turn by hand**](../doc/3d/main-board.html): download this page and open it in
a browser; it works without network. Its sources are in `tools/board_3d/`.
![In the case](../doc/img/power-board-case.png)
![From below: the camera board](../doc/img/power-board-3d-below.png)

> **Never made yet.** The files are checked (below), and the power circuit is
> simulated, but no board has been built. Lay your parts on the 1:1 plan before
> ordering, and order the smallest quantity first.

## Files

```
fabrication/..._gerber.zip      to send to the board maker
fabrication/..._plan_1-1.pdf    the board at 1:1, to print at 100 %
fabrication/..._bom.csv         bill of materials
reef_colorimeter_power.kicad_*  KiCad 7 project, routed
generate_pcb.py, autoroute.py   the source (edit these, not the KiCad files)
```

Order: 2 layers, 100 x 100 mm, 1.6 mm, copper 1 oz, any colour. No assembly.

## Parts list

Same list in `fabrication/..._bom.csv`.

| Qty | Part | On the board | Note |
|---|---|---|---|
| 2 | JST PH connector S2B-PH-K, 2 pins, right angle | J2 J3 | and its plug with wires |
| 1 | LED 3 mm red | D1 | optional |
| 1 | LED 3 mm green | D2 | optional |
| 3 | Resistor 1k, 1/4 W, 6.3 mm body | R9 R14 R15 |  |
| 2 | Schottky diode 1N5819, DO-41 | D3 D6 |  |
| 2 | P-channel MOSFET NDP6020P, TO-220 | Q1 Q4 | no longer made, old stock; or Q6 and Q7 |
| 4 | Resistor 10k, 1/4 W, 6.3 mm body | R2 R4 R10 R13 |  |
| 4 | Resistor 100k, 1/4 W, 6.3 mm body | R1 R3 R8 R12 |  |
| 3 | Ceramic disc capacitor 100 nF, 16 V or more, pitch 5 mm | C5 C6 C7 |  |
| 2 | NPN transistor PN2222A, TO-92 (E B C) | Q2 Q5 | a P2N2222A has its pins the other way round |
| 4 | Diode 1N4148, DO-35 | D4 D5 D7 D8 | D8 only with D9 |
| 2 | P-channel MOSFET AO3401A, SOT-23 | Q6 Q7 | only in place of Q1 and Q4, never both |
| 1 | Pin header 1 x 2 and a jumper | JP1 | optional: bypass of the power switch |
| 1 | Electrolytic capacitor 100 uF, 10 V or more, 6.3 x 11 mm, pitch 2.5 mm | C3 |  |
| 1 | Electrolytic capacitor 220 uF, 10 V, 6.3 x 11 mm, pitch 2.5 mm | C4 | 11.5 mm high at most |
| 1 | N-channel MOSFET IRLZ44N, TO-220 | Q3 | the L matters: not an IRFZ44N |
| 1 | Resistor 100, 1/4 W, 6.3 mm body | R7 |  |
| 1 | Passive magnetic buzzer 12 x 8.5 mm, 16 ohm, pins 7.6 mm apart | BZ1 |  |
| 1 | Resistor 200k, 1/4 W, 6.3 mm body | R11 |  |
| 1 | Female header 1 x 4, pitch 2.54 mm, 8.5 mm high | J5 |  |
| 1 | Rotary encoder EC11 with push button, vertical, 20 mm shaft | SW1 | and a knob of 16 mm at most |
| 1 | Addressable RGB LED PL9823-F5, 5 mm | D9 | optional |
| 2 | Female header 1 x 20, pitch 2.54 mm, 8.5 mm high | J6 J7 | bottom side |

| Qty | Modules and hardware | Note |
|---|---|---|
| 1 | Freenove ESP32-S3-WROOM CAM (FNK0085), with its pins |  |
| 1 | OLED screen 0.96 in, SSD1306, I2C, pins GND VDD SCK SDA | 24.7 x 27 mm |
| 1 | TP4056 USB-C charger module WITH protection (pads OUT and B) | 17.5 x 28 mm, USB-C in the middle of the short side |
| 1 | MT3608 step-up module, USB-C version | 17.5 x 30 mm, set to 5.2 V first |
| 1 | LiPo cell 3.7 V, 2000 mAh (103450) | check the polarity of its plug |
| 1 | White LED strip, 5 V (COB, high CRI) | 4 pieces in a square |
| 1 | Knob for a 6 mm shaft, 16 mm or less |  |
| 12 | M3 x 8 self-tapping screw | 6 board, 4 panel, 2 clamp |
| 1 | Male pin strip, 2.54 mm, 10 pins | cut one by one: 6 under the charger, 4 under the step-up |

## In place of the NDP6020P

`Q1` and `Q4` must be fully on with the 3 V of a nearly empty cell. The
NDP6020P is specified down to 2.5 V, but it is no longer made, and no other
TO-220 with that guarantee was found.

| Part | Where | Notes |
|---|---|---|
| NDP6020P, TO-220 | `Q1` `Q4`, top side | old stock |
| **AO3401A**, SOT-23 | `Q6` `Q7`, bottom side | still made, 85 mOhm at most at 2.5 V, 4 A, gate up to 12 V |
| IRLML6402, SOT-23 | `Q6` `Q7`, bottom side | same pins |

`Q6` takes the place of `Q1`, `Q7` that of `Q4`: solder one **or** the other,
never both. A SOT-23 is 3 mm long: tin one pad, hold the part with tweezers,
melt, then solder the two other legs. Solder them first, before the rows of
headers.

**Not suitable:** IRF9540, IRF4905, IRF9Z34, FQP27P06 and the like: they need
4.5 to 10 V on the gate.

## Check before ordering

Print the plan at 100 %, check the 100 mm bar, then lay on it:

1. **the camera board**: its two rows of pins on the two rows of 20 holes
   (25.4 mm apart). Only for the Freenove board: its GND is at the USB end;
2. **the knob**: 5 pins and 2 lugs;
3. **the buzzer**: 7.6 mm between its pins (some have 6.5 mm);
4. **the screen**: pins in the order GND VDD SCK SDA. Some modules have VDD
   first: they would be destroyed;
5. **the charger and the step-up**: their holes were measured on photos. Lay
   each module on its outline: a pin must go through every hole, 6 for the
   charger, 4 for the step-up.

## What is on it

| Block | Parts | Notes |
|---|---|---|
| Charge | `U1` TP4056 USB-C module **with protection**, on 6 pins; cell on `J2` | its USB-C socket reaches past the back edge: it is the charging port |
| Charge LEDs (optional) | `D1` red, `D2` green, `R14` `R15`, `P5` | two thin wires from pins 7 (CHRG) and 6 (STDBY) of the TP4056 chip |
| USB or cell | `D3`, `Q4`, `R13` | with USB, the board runs from USB and the cell only charges |
| Power switch | `Q1`, `Q2`, `R1`-`R4`, `C5`, `D4` `D5` | the knob switches on, GPIO46 keeps on, the ESP switches off |
| 5 V | `U2` MT3608 USB-C module, on 4 pins; `C3` `C4`, `D6` | **set it to 5.2 V before soldering it** |
| Level of the cell | `R11` 200k, `R12` 100k, `C6` | a third of the voltage on GPIO2; draws nothing when off |
| Light | `Q3`, `R7` `R8`, strip on `J3` | GPIO14, 5 V strip |
| Buzzer | `BZ1`, `Q5`, `R9` `R10`, `D7` | GPIO3 |
| Screen | socket `J5` | SDA 21, SCL 47, 3.3 V |
| Knob | `SW1` EC11, shaft 20 mm | A 41, B 42, push 1 |
| State LED (optional) | `D9` PL9823, `D8`, `C7` | GPIO48, same signal as the LED of the camera board |

## Assembly

1. Set the step-up to 5.2 V, alone, with a voltmeter on VOUT.
2. Solder from the lowest to the highest: resistors, diodes (ring on the `K`
   side), `C5` to `C7`, transistors (TO-220 lying flat), connectors, `C3` `C4`
   (+ on the square pad), buzzer, LEDs, knob.
3. Solder the two rows of 20 female contacts **on the bottom side**.
4. The two modules stand on pins: cut 10 single pins from a male strip, put them
   in the board, short end up, lay the module on their black bases, check that it
   is level, solder on top, then below. They are soldered for good: a female
   header would be too high for the deck.
5. **Check the polarity of the plug of your cell** against the + and - of `J2`:
   there is no rule, many are reversed, and a reversed cell destroys the charger.

## First power on, step by step

1. Nothing plugged under the board, no screen. Cell on `J2`: `VIN+` must be at 0 V (on the pin of `U2`).
2. Hold the knob: `VIN+` at the voltage of the cell, `VOUT+` at 5.2 V. Release: 0 V.
3. Flash the camera board with the packages below, **on its own**.
4. Cell unplugged, plug the camera board and the screen. Cell back, hold the knob 1.5 s.

If the power switch gives trouble, a jumper on `ALWAYS ON` bypasses it: the
board then works as before, with the deep sleep.

## Firmware

```yaml
packages:
  reef_colorimeter:
    files:        # your list, with this one
      - esphome/packages/main-board.yaml   # in place of battery, sleep, power-latch, light and light-relay
```

The level of the cell shows on the screen, in the menu, in Home Assistant, on
the card and, with `led-rgb`, on the LED. With USB plugged, the battery voltage
reads about 4.6 V: it is the USB supply, not the cell, whose level is then
unknown. `D1` and `D2` tell when the charge is over. A PL9823 has red and green swapped compared with the LED of the
camera board: both cannot be right, `rgb_led_order: RGB` suits the PL9823.

## The case

The board fits in the deck above the lid: 15.2 mm between its top and the
control panel, 12.7 mm behind it. Its parts are in `../cad/exports/power-board/`:

| Part | Print it? |
|---|---|
| `09_top_deck` | yes: notch of the charging port, holes of the charge LEDs and of the buzzer |
| `10_top_panel` | yes: window of the screen, hole of the knob, LED |
| `17_pcb_socle` | yes: six posts, and the wall that closes the back under the port |
| `11_battery_tray` | yes, unless the old tray is already glued (it fits) |
| `07_hat` | only if not printed yet: the engraved marks alone differ |

Take off the cable duct, the tray of the step-up and the relay mount if they are
glued on the lid: the socle takes their place. Solder the LEDs high: `D9` about
8 mm above the board, `D1` and `D2` about 7 mm, to bring them near their holes.

## Checks done

- Schematic and board have the same connections (33 nets, 146 pins).
- The Gerber and drill files were read back, and the copper followed from hole
  to hole: no open circuit, no short circuit, no difference with the schematic.
- KiCad design rules: no copper, hole or connection error. What remains is
  silkscreen texts that touch lines.
- The rows of the camera board match a board wired by hand that works. The
  former version had the right-hand row shifted by one pin: do not use it.
- The case with the board in it passes `cad/validate_chamber.py`: nothing touches,
  a USB-C plug reaches the port, the screen and the knob face their openings.
- Power circuit simulated from 3.0 to 4.2 V: 0.8 A at switch on (12 A without
  `R4` and `C5`), no cut when USB is plugged or removed.

Not done: no electrical rules check (KiCad 7 has no command line for it), no
board made.
