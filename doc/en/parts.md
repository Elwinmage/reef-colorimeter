<!-- made by pcb/parts_list.py: edit the texts there -->
# Main board: parts list

Everything to buy for the main board. **Mark** is the name printed on the board, next to the place of the part.

> No board has been made yet: lay your parts on the [1:1 plan](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), printed at 100 %, before ordering.

## Modules

| Qty | Part | Mark | To know |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), with its pins | `CAMERA BOARD` | plugs under the board |
| **1** | **OLED screen 0.96"**, SSD1306, I2C, 24.7 x 27 mm | `SCREEN` | pins in the order GND VDD SCK SDA |
| **1** | **TP4056 USB-C charger, with protection**, 17.5 x 28 mm | `TP4056` | it must have both OUT and B pads |
| **1** | **MT3608 step-up, USB-C version**, 17.5 x 30 mm | `MT3608` | **set it to 5.2 V before soldering it** |
| **1** | **LiPo cell 3.7 V, 2000 mAh** (103450) | `BATTERY` | **check the polarity of its plug**: reversed, it destroys the charger |
| **1** | **White LED strip, 5 V**, COB, CRI 90 or more | `LED STRIP` | 20 cm: 4 pieces of 5 cm in a square |

## Resistors

All 1/4 W, body 6.3 mm long. No direction.

| Qty | Part | Mark | To know |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 and R15 only with D1 and D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Capacitors

| Qty | Part | Mark | To know |
|:---:|---|---|---|
| **3** | **100 nF ceramic**, 16 V or more, pitch 5 mm | `C5` `C6` `C7` | C7 only with D9 |
| **1** | **100 µF electrolytic**, 10 V or more, 6.3 x 11 mm | `C3` | + on the square pad |
| **1** | **220 µF electrolytic**, 10 V, 6.3 x 11 mm | `C4` | + on the square pad; 11.5 mm high at most |

## Diodes and LEDs

| Qty | Part | Mark | To know |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | ring on the K side; D8 only with D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | ring on the K side |
| **1** | **Red LED**, 3 mm | `D1` | optional: charging |
| **1** | **Green LED**, 3 mm | `D2` | optional: charged |
| **1** | **RGB LED PL9823-F5**, 5 mm | `D9` | optional: state LED |

## Transistors

| Qty | Part | Mark | To know |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**or**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**or**<br>`Q6` `Q7` | **one or the other, never both.** NDP6020P: top side, easy to solder, but no longer made. AO3401A: bottom side, tiny, still made |
| **1** | **IRLZ44N**, TO-220 | `Q3` | with an L: not an IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | not a P2N2222A, whose pins are reversed |

## Knob, buzzer and connectors

| Qty | Part | Mark | To know |
|:---:|---|---|---|
| **1** | **EC11 encoder** with push button, vertical, 20 mm shaft | `KNOB` |  |
| **1** | **Knob cap**, pushed on the shaft of the encoder (6 mm) | `KNOB` | **often supplied with the encoder**; same shaft shape (D or splined), 16 mm wide at most |
| **1** | **Passive magnetic buzzer** 12 x 8.5 mm, 16 Ω | `BZ1` | pins 7.6 mm apart (some have 6.5 mm) |
| **2** | **JST PH connector**, 2 pins, right angle (S2B-PH-K) | `BATTERY` `LED STRIP` | battery and light; with a wired plug for the strip |
| **1** | **Female header 1 x 4**, 2.54 mm, 8.5 mm high | `SCREEN` | for the screen |
| **2** | **Female header 1 x 20**, 2.54 mm, 8.5 mm high | `CAMERA BOARD` | for the camera board, soldered on the **bottom** side |
| **1** | **Male pin strip**, 2.54 mm, 10 pins | `TP4056` `MT3608` | cut one by one: 6 for the charger, 4 for the step-up |
| **1** | **Pin header 1 x 2** and its jumper | `ALWAYS ON` | optional: "ALWAYS ON", bypasses the power switch |

## Screws

| Qty | Part | Mark | To know |
|:---:|---|---|---|
| **12** | **M3 x 8 self-tapping screw** |  | 6 for the board, 4 for the panel, 2 for the clamp |

## Where the marks are

![Where the marks are](../img/power-board-pcb.png)

Same list as a [spreadsheet](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (in English).

Assembly, and what replaces the NDP6020P: [`pcb/README.md`](../../pcb/README.md).
