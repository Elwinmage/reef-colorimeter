[← Back to the main page](../../README.md)

<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/>](../fr/guide.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/>](../de/guide.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/>](../es/guide.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/>](../it/guide.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/>](../nl/guide.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/>](../pl/guide.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>](../pt/guide.pt.md)

# Reef colorimeter: building, setting up and using it

The colorimeter reads colorimetric water tests (nitrate, nitrite, iodine...)
in place of the eye: the vial stands in a closed chamber, always under the
same light, a camera photographs it and compares its colour with the chart of
the kit, photographed once.

> **Status.** The firmware compiles for both boards and its logic is tested on
> a computer with a simulated chamber, but **nothing has run on a real board
> yet**, and no part has been printed. See *Known limits*.

![Building and using the colorimeter, 2 minutes](../img/video-en.webp)

**Video (2 min):** the chamber assembled part by part, three vials read, then Home Assistant and assisted dosing. Also with [French captions](../img/video-fr.webp).

## 1. Three ways to use it

The same firmware does all three, at once:

| | What it takes | How |
|---|---|---|
| **Alone** | a screen and 1 to 3 buttons | pick the test, start timers and measure with the buttons, read the value on the screen |
| **Portable** | a phone | the device opens its own Wi-Fi and serves its page: everything from the browser, no Home Assistant, no network |
| **Home Assistant** | the ESPHome integration | entities, actions, Lovelace card; values recorded in reeftank |

In all three the values go to Home Assistant as soon as it can be reached;
otherwise they wait in the device (up to 50) and leave when it comes back,
with their date. Without network the device has no clock: the page gives it
the time of the phone when it is opened, and earlier values are dated by their
age as long as the device does not restart.

## 2. The minimal build

What it takes to measure, and nothing more: the printed chamber, a camera
board and a light. Without screen or buttons, everything is done from the page
of the device (phone or computer) or from Home Assistant. All the rest is an
option, added whenever you like (§3). The references of all the parts are
gathered in §3.10.

| | What it takes |
|---|---|
| Board | a **Freenove ESP32-S3-WROOM CAM** or a **Seeed XIAO ESP32S3 Sense**, powered by its USB cable |
| Light | 20 cm of **white 5 V COB LED strip**, CRI 90 or more, 4000 to 5000 K, 8 mm wide, to cut in four pieces of 5 cm; a logic-level MOSFET to switch it (IRLZ44N, or a dual AOD4184 module); two resistors, 220 Ω and 10 kΩ |
| Printed parts | the hood `01`, the sled `02`, the vial plate `03`, the calibration plate of each kit brand (`04` Red Sea, `05` Colombo), the diffuser `06`, the hat `07`, the board holder `08` and its clamp `12` |
| Small supplies | two 20 mm squares of matte grey card (the witnesses of the vial plate), glue, two M3 x 8 self-tapping screws (the clamp), two bits of 1.75 mm filament (the locating pins of the holder) |

**Assembly.** The hood stands on the table, the diffuser on it, the hat on
top, with the light glued inside its frame. The board goes in its holder,
glued on the lid (below). The sled slides in from the front with a white
plate. Printing, details and sizes to adjust: [`cad/README.md`](../../cad/README.md).

**The board holder** (parts `08` and `12`, for the Freenove board).

![The board holder](../img/board-holder.png)

*Left, the holder on the lid; right, the board in place. 1 hooks of the
antenna, 2 pocket and seat of the camera, 3 faces the shield and the USB
sockets rest on, 4 front stops, 5 back stops, 6 posts of the clamp, 7 locating
pins, 8 clamp.*

![The board holder, cut along the board](../img/board-holder-section.png)

*Cut along the board, antenna on the left. 1 hook, 2 camera on its seat,
3 lens in the hole of the lid, 4 shield of the module on its face, 5 USB socket
on its face, 6 lip of the clamp on the back of the board, 7 locating pin. The
large green rectangle behind is a row of pins.*

The board lies **camera down, pins up**, USB sockets towards the back. The
shield of its module and its two USB sockets rest on two faces of the holder;
the solder of the pins touches nothing. The camera, loose at the end of its
ribbon, goes down into a pocket whose floor is its seat: this pocket, not the
board, puts the lens on the axis.

1. **Glue the holder.** Its outline is engraved in the lid, and two blind
   holes of 2 mm there match those of the holder: push two bits of 1.75 mm
   filament, 6 mm long, into them, they keep the holder in place while the
   glue sets. The pocket of the camera ends up over the hole of the lid.
2. **Hold the board at an angle**, USB end about 30 degrees up, and slide it
   along its length until the antenna is under the two hooks.
3. **Fold the board down.** The camera enters its pocket from the side of the
   USB sockets (the pocket is 1.8 mm longer on that side for this) and the
   board lands between its four stops. If the camera, hanging on its ribbon,
   does not go in by itself, guide it from the side of the holder, which is
   open. The memory card can stay in its slot.
4. **Screw the clamp** on its two posts, its lip on the back of the board,
   between the two rows of pins: two M3 x 8 screws, gently. The lip touches
   the board before the feet touch the posts: the screws hold the board.

To take the board out: the two screws, the clamp, then lift the USB end; the
wires can stay plugged. The USB sockets stay free under the clamp, and the
notch of the deck lets a cable reach either of them.

The BOOT and RST buttons of the board, and its LEDs, end up underneath, out
of reach. Flash the board before mounting it, or through the socket marked
`USB-UART` on the back of the board (readable once the board is in place),
which should put it in flashing mode by itself; later updates go over Wi-Fi.

> **Two sizes to check before printing.** The height of the square base of
> the camera (`cam_sq_h`, 2.5 mm, estimated from a photo): the seat is 0.3 mm
> lower; with a taller base the board would rest on the camera, with a lower
> one the camera would have play. And the height of the shield and of the USB
> sockets over the board (`comp_h`, 3.2 mm): lay the board flat on a table,
> camera aside, both must touch it together.

Left loose, the camera is held by its pocket on three sides and by the shield
above it; towards the USB sockets it keeps 1.8 mm. A piece of thin
double-sided tape between it and the shield takes this play away: stick it at
the first assembly, with the camera in its pocket, so that it sets in the
right place.

The XIAO has no holder yet.

**Light.** Four pieces of strip of 5 cm, cut at the marks, one in the middle
of each inner wall of the frame of the hat, joined in parallel: the `+`
together, the `-` together. No need to go all around the frame: for a strip
of 8 W per metre, four pieces draw about 0.3 A, the whole perimeter 0.8 A
(look at the power per metre of yours).

No addressable RGB LEDs (WS2812, "NeoPixel") for this light. Their white is
made of three narrow bands, red, green and blue: the vial and the printed
chart, made to look alike under a continuous white light, no longer compare
as well. And their dimming chops the light, which leaves bands on the
pictures.

**Wiring.**

1. The `+` of the pieces to 5 V.
2. The `-` of the pieces to the drain of the MOSFET; the source of the MOSFET
   to GND, the same GND as the board.
3. The gate of the MOSFET to the light pin (GPIO14 on the Freenove, GPIO1 /
   D0 on the XIAO) through the 220 Ω resistor, and the 10 kΩ between the gate
   and GND: it keeps the light off while the board starts.

A 5 V relay module instead of the MOSFET works too (`light-relay` package,
§3.5); and the main board of `pcb/` has its own MOSFET.

Avoid "IRF520" modules: that MOSFET is made for 10 V on its gate, with the
3.3 V of the board it conducts poorly. Keep the light at 100 %: dimmed, an LED
flickers and leaves bands on the pictures.

**Firmware.** A ready-made image (§4), or a YAML of four packages:

```yaml
packages:
  reef_colorimeter:
    url: https://github.com/Elwinmage/reef-colorimeter
    ref: main
    files:
      - esphome/packages/source-github.yaml
      - esphome/packages/core.yaml
      - esphome/packages/light.yaml
      - esphome/packages/board-freenove-s3-cam.yaml   # or board-xiao-s3-sense.yaml
```

**What you get.** The page of the device does everything: station setup,
calibration, timers, measurement, history (§5 and §6). Home Assistant receives
the values, with its entities and its Lovelace card (§7). What is missing
without options: doing without the phone (screen and buttons), hearing the end
of a timer (sound), leaving the wall socket (battery).

## 3. Options

Each option is added on its own: one ESPHome package (a line in the YAML), a
few wires, and for those that show, a part or an option of the CAD model.

| Option | What it brings | Parts | ESPHome package | CAD |
|---|---|---|---|---|
| [Sled switch](#31-sled-switch-is-the-sled-closed) | no measurement with the sled open; the measurement starts when it closes | a reed switch and a magnet | `sled-switch` | pockets in the hood and the sled (`sled_switch`) |
| [Screen](#33-screen) | read the test and the value on the device | I2C OLED 0.96", 0.91" or 1.3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | deck `09` and panel `10` (`deck_screen`) |
| [Buttons](#34-buttons) | pick the test, start timers and measure without a phone | 1 to 3 push buttons, or a knob | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | panel `10` (`deck_buttons`) |
| [Battery](#35-battery-and-charging) | no wall socket | 1S LiPo, charger, 5 V booster | `battery` | tray `11` and charger port (`deck_battery`) |
| [Sound](#36-sound-beep-or-voice) | hear the end of a timer | passive buzzer, or I2S amplifier and speaker | `buzzer`, `speaker`, `voice-fr`, `voice-en` | deck `09` (`deck_sound`) |
| [State LED](#37-state-led) | the state at a glance | one addressable RGB LED | `led-rgb` | panel `10` (`deck_leds`) |
| [Memory card](#38-memory-card) | keep the calibration photos and the last measurements | a micro-SD card | `sd-card-freenove`, `sd-card-xiao` | |

The options of the CAD model (`sled_switch`, `deck_...`) are chosen when the
script that generates the parts is run, see [`cad/README.md`](../../cad/README.md).
The files of the repository are those of the default values: sled switch,
0.96" screen, three buttons, one LED, buzzer, battery.

### 3.1 Sled switch: is the sled closed?

A switch tells whether the sled is pushed home. With the sled open the
measurement is refused; when it closes on a vial that was waiting on its
timer, the measurement starts by itself (*Measure when the sled closes*
setting: never, when a vial is ready, each time).

![Sled switch](../img/sled-switch.png)

*The device seen from behind and from below. 1: the reed switch in its pocket.
2: the groove of its wires. 3: the magnet under the sled floor.*

**Parts**: a glass reed switch of 2 x 14 mm, normally open, with a
sensitivity of 10-15 AT: the usual part is the MKA-14103, sold in packs; from
Littelfuse, the FLEX-14-10-15, with more flexible leads. A neodymium disc
magnet of 10 x 2 mm; two thin wires.

**Fitting.**

1. Glue the magnet in the round pocket under the sled floor, at its back edge.
   It must not stick out: the sled slides on the table.
2. The reed switch stands in the pocket of the back wall of the hood. The
   pocket is open to the outside and closed on the chamber side: the wall
   stays light-tight. Cut the leads to 3 mm and solder a wire to each: the
   glass goes in the middle of the pocket, which leaves that room at each
   end. The wire of the lower lead comes back up over the glass. Never bend a
   lead right at the glass (hold it with pliers between the glass and the
   bend): the glass cracks.
3. Both wires go up the groove, on the hood then on the hat, pass under the
   skirt of the deck and reach the lid. Black tape over them holds them.
4. One wire goes to the pin of the switch, the other to GND.

**Before gluing**, check with a multimeter (continuity) that the switch closes
with the sled pushed in and opens once it is pulled out by a centimetre or two.
If it does not close, push the reed switch down to the bottom of its pocket,
or take a bigger magnet (`mag_d`).

The switch tells that the sled is pushed in, not that it is closed to the
millimetre: by the computation it closes a few millimetres before the stop. If
it stays closed too far, a less sensitive reed switch (15-20 AT) narrows that
margin.

**Pin**: by default the pin of button C (GPIO42 on the Freenove, GPIO4 on the
XIAO), so two buttons at most with the switch. Give it another free pin with
`sled_pin`. Not GPIO0: a switch closed at power-up would keep the board from
starting.

**CAD**: `sled_switch` = 1 (default) cuts the pocket of the reed switch, the
groove and the pocket of the magnet; 0 leaves the hood and the sled plain. The
sizes follow your parts: `reed_l`, `reed_w`, `reed_depth` for the reed switch,
`mag_d`, `mag_t` for the magnet, `sw_off` to move the whole along the wall. A
micro switch works too as far as the firmware goes, but nothing is drawn for
it.

> The position of the magnet relative to the reed switch is computed (the
> magnet is 7 mm in front of the reed switch and 3.5 mm under the bottom of
> its pocket), not tried: hence the multimeter check. A magnet of 8 x 2 mm is
> closer to the limit.

### 3.2 The top deck

The screen, the buttons, the LED and the sound are mounted on the **deck**
(`09`), a cover standing on the lid over the electronics, and on its **panel**
(`10`), screwed on it. The deck also hides the battery. Without it the board
simply stays in its holder, in the open.

![Top deck, exploded](../img/top-deck-exploded.png)

Nothing to glue: the deck is held by its skirt around the hat, the panel by
four M3 x 8 self-tapping screws. Everything is wired on the panel, flat on the
table, before it is screwed on. Sixteen panels are ready to print in
`cad/exports/stl/panels/`: each screen (none, 0.96", 0.91", 1.3") with 0 to 3
buttons. Measure your screen module before printing: the boards of these small
screens differ from one maker to the next.
Four more have the knob instead of the buttons (`panel_*_knob.stl`).

### 3.3 Screen

A small I2C OLED screen shows the selected test, the timers and the value.

![0.96" screen](../img/screen-096.png)

| Module | Package | CAD |
|---|---|---|
| 0.96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0.91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1.3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Wiring**: VCC to 3V3, GND, SDA and SCL (GPIO21 / GPIO47 on the Freenove,
GPIO5 / GPIO6 on the XIAO).

**CAD**: the 0.96" board is screwed under the window by its four holes (20 x
22 mm apart) on four posts as high as its glass, with M2 x 4 self-tapping
screws: the glass rests against the panel. The other screens sit in a small
frame under the window, two drops of glue hold them.

### 3.4 Buttons

One, two or three buttons, or a knob, to do everything without a phone: pick
the test, start a timer, measure. What each press does is in §6.

**Parts**: push buttons wired between their pin and GND (the pull-up is
internal). Mechanical keyboard switches (Cherry MX style) are a good choice:
they snap in the panel and take a key cap. Round 12 mm panel buttons work too
(`deck_button_type` = 2). The knob is a rotary encoder with push button (EC11,
KY-040), instead of the buttons.

**The knob on the panel** (`deck_button_type` = 3, the default): its bushing
goes through a 7.4 mm hole and its nut tightens it from above. Underneath, a
shallow ring takes its small anti-rotation lug whichever way it is turned
(`enc_lug_r`, 6 mm from the shaft: check yours, or cut the lug off and set
`enc_lug_depth` = 0). Its body hangs 12 mm under the panel, clear of
everything in the deck.

![Panel with the screen and the knob, seen from underneath](../img/panel-knob.png)

*Seen from underneath. 1 posts of the screen board, 2 screen board, 3 knob, 4
ring of its lug around the hole of its bushing.*

**Wiring the knob.** A bare EC11 has three pins on one side and two on the
other. Of the three, the middle one (C) goes to GND and the two others (A, B)
to the pins of the table; the two pins of the other side are the push button,
one to GND and one to the pin of button A. No resistor is needed, the pull-ups
are internal. On a KY-040 module: `CLK` is A, `DT` is B, `SW` the push button,
`GND` to GND, and `+` to 3.3 V, never to 5 V (its pull-up resistors would put
5 V on the pins of the ESP32); `+` can also stay unconnected.

One click must move one test. If a click skips a test or does nothing every
other time, set `encoder_resolution`: `"1"` (the default) for the usual EC11
with 20 clicks and 20 pulses a turn and for the KY-040, `"2"` for the EC11
with 30 clicks and 15 pulses. If the list runs backwards, swap the A and B
wires (or `encoder_a_pin` and `encoder_b_pin`).

| | Freenove | XIAO | Package |
|---|---|---|---|
| Button A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Knob A / B (its push button is button A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

For a first try on the Freenove without soldering, board on the table:
`button_a_pin: GPIO0` (the BOOT button of the board) with `buttons-1`. Once the
board is in its holder, this button is underneath.

A three-key USB macro pad cannot be used: it is a USB keyboard, and the
firmware has no USB keyboard host. Three keyboard switches wired to GPIOs feel
the same.

**CAD**: `deck_buttons` (0 to 3) and `deck_button_type`.

### 3.5 Battery and charging

On battery the device goes anywhere. The `battery` package reports the level
and brings the deep sleep (package `sleep`): the device sleeps after five idle
minutes (`sleep_after`, changed from the menu, *Settings > Sleep after*, or
from the page), when *Power off* is chosen in the menu, and when the cell is
empty (`battery_empty`, 3.35 V). Button A (the push of the knob) wakes it up,
so at least one button or the knob is needed, on an RTC pin (GPIO0 to
GPIO21). By itself it never sleeps during a measurement, a timer, a vial that
waits, a question on the screen or with the menu open. *Power off* puts it to
sleep anyway, once confirmed: running timers are lost, as on any restart. The
`sleep` package alone gives the deep sleep without the battery level.

Asleep, the ESP32-S3 draws about ten µA and the screen is off, but what stays
powered goes on drawing: the power LED of the board, the one of a relay
module, the booster, the regulator of the screen (a few mA in all). For a
device put away for weeks, cut the cell with a switch.

![Under the deck](../img/top-deck-inside.png)

*The deck opened: the battery in its tray, the charger board behind it, its
USB-C socket in the back wall, the step-up in front of the camera board, the
relay on the right.*

**The battery**: a flat single-cell LiPo (3.7 V). The tray is made for a
103450 (52 x 35 x 10 mm, about 2000 mAh); `batt_l` and `batt_w` fit another.

**With the Freenove board**, which has no charger, two modules are needed:

- a **TP4056 USB-C charger, with protection** (28 x 17.5 mm);
- a **5 V booster**: an MT3608, or a booster with a fixed 5 V output of at
  least 1 A.

Wiring:

1. the battery on `B+` and `B-` of the charger;
2. `OUT+` and `OUT-` of the charger on the input of the booster;
3. the output of the booster on `5V` and `GND` of the board, and on the LED
   strip;
4. for the level: two 100 kΩ resistors in series between `B+` and GND, their
   middle point on GPIO2.

> **Set the MT3608 before connecting the board.** Its output is adjustable
> and can reach 28 V: turn its screw with a multimeter on the output until it
> reads 5.0 to 5.1 V, and only then connect. A fixed-output booster needs no
> setting.

To avoid: "power bank" modules built on the IP5306 chip. They cut their
output when less than 50 mA is drawn for about thirty seconds: asleep, the
device would lose its power and button A would no longer wake it up.

**Where everything goes.** With the Freenove, each module has its own part
glued on the lid, inside an engraved outline, and a cable duct links them
(`deck_power` = 1, the default):

![Power on the lid, seen from above](../img/power-layout.png)

*Seen from above, deck removed. 1 USB-C port (the socket of the charger),
2 charger, 3 battery, 4 step-up, 5 relay of the light, 6 cable duct, 7 hole of
the LED strip wires, 8 camera board. Orange: battery side (3.7 V); red: 5 V;
yellow: LED strip; dashed blue: signal of the relay. Each colour is a pair of
wires (`+` and GND), except the signal.*

![The same in perspective](../img/power-modules.png)

- **USB-C port**: the socket of the charger board itself. It sticks out a
  little past the back face of the hat, in a notch of the deck open at the
  bottom: the deck comes off without touching it. Everything is powered and
  charged through it. (`usbc_panel` = 1 gives back a panel socket in a part of
  its own, `13`, wired to `IN+` / `IN-` of the charger.)
- **Charger**: in its pocket behind the battery, its socket towards the back.
- **MT3608 step-up** (`14`, 30 x 17.5 mm): in a frame in front of the camera
  board, under the panel. Its input (`VIN`, the end of its own USB-C socket,
  which stays unused) on the left, towards the charger; its output on the
  right; its trimmer towards the back.
- **Relay** (`15`): right of the camera board, `S + -` pins to the front, screw
  terminal to the back. For a board with a hole in each corner (JQC3F relay,
  `relay_holes` = 4): four posts with a peg in each hole; a drop of hot glue
  holds it for good. Its sizes come from a photo (26 x 34 mm, holes 3 mm from
  the edges): **measure the board** before printing part `15` (`relay_w`,
  `relay_l`, `relay_hole_edge`). The slim board with an optocoupler and two
  holes is `relay_holes` = 2.
- **Cable duct** (`16`): one part, from behind the battery to the step-up and
  on to the relay. Tabs keep the wires in; they leave it over the wall where
  needed.
- **LED strip wires**: they come up through a 6 mm hole in the lid, just
  behind the screw terminal of the relay (`led_cable` = 1), instead of leaving
  through the back of the hat.
- **Buzzer**: in its ring under the deck, 20 mm from the right edge: it stays
  3 mm above the relay.

**Wiring** (the colours of the drawing):

1. nothing to wire for the USB: the charger's own socket is the port;
2. battery to `B+` / `B-`;
3. `OUT+` / `OUT-` of the charger to `VIN+` / `VIN-` of the step-up, through the
   duct;
4. `OUT+` / `OUT-` of the step-up (set to 5.0-5.1 V before anything is
   connected) to `5V` and `GND` of the board, through the duct (these two pins
   are at the end of the left row, USB side); and to `+` / `-` of the relay,
   and to its `COM` contact;
5. `NO` contact of the relay to the `+` of the strip; the `-` of the strip to GND;
6. `S` of the relay to the light pin (GPIO14 on the Freenove);
7. battery divider on GPIO2, as above.

> **With a panel socket** (`usbc_panel` = 1), if nothing happens with a USB-C
> charger and a C-to-C cable, the socket lacks the resistors that announce a
> device to the charger: use an A-to-C cable, which always works.

**Relay instead of MOSFET.** A relay only does on and off, and it clicks for
every picture; its coil draws about 70 mA while the light is on. In the YAML,
the `light-relay` package replaces `light`. Most of these boards switch on when
their input is high; if yours switches on when it is low, set
`light_relay_inverted: "true"` and check that it does release with the pin at
3.3 V: some 5 V boards stay on, and then need a transistor.

**Your 12 x 8.5 mm buzzer** is most likely a "12085" passive magnetic buzzer of
16 ohm: it needs a transistor (an S8050 or a 2N2222, 1 kohm in the base, a
1N4148 diode across the buzzer), not the pin directly.

**The main board** (`deck_power` = 2) puts everything on one board of
100 x 100 mm, in [`pcb/`](../../pcb/README.md): charger, step-up, power switch
(next to nothing is drawn once off), light, buzzer, and the screen and the
knob, right under the panel. Parts to solder with an iron; the charger and the
step-up stay the TP4056 and MT3608 USB-C modules, soldered on pins. The camera
board plugs under it, and it is screwed on six posts (`17`). Only the battery
and the LED strip are wired, each on its connector. Set the step-up to 5.2 V
before soldering it, and check the polarity of the battery plug.

[**Parts list**](parts.md)

![The main board in the case](../img/power-board-case.png)

Firmware: `main-board` stands for `battery`, `sleep`, `power-latch` and `light`
(remove them, and `light-relay`). The level of the battery shows at the top right
of the screen, in *Settings > System*, in Home Assistant and on the card; with
`led-rgb`, the LED gives it at start (green, orange, red, white on USB), then
flashes red when nearly empty. It is an estimate. Print `09`, `10`, `11` and `17` from
`cad/exports/power-board/`; a hat already printed can stay, only its engraved
marks differ. The Gerber files and the parts list are ready, but no board has
been made yet: see [`pcb/README.md`](../../pcb/README.md).

**With the XIAO**, no module: the board has its own charger. The battery is
soldered on the `BAT+` and `BAT-` pads under the board and charges through the
USB-C socket of the board, slowly (about 100 mA: some twenty hours for
2000 mAh, a 500 to 1000 mAh battery is enough). But on battery the XIAO gives
no 5 V any more: the light needs its own 5 V booster, between `BAT+` and the
`+` of the strip (set beforehand, as above). The divider is still needed for
the level, on GPIO9 (D10); with the memory card that pin is taken: give
another one with `battery_pin`.

Without the divider the level shown means nothing, but sleeping works.

**CAD**: `deck_battery` = 1 (default) gives the battery tray, the pocket of
the charger board (`chg_board_l`, `chg_board_w`) and the notch of its socket
in the back of the deck; 2 gives the tray alone, for the XIAO; 0 nothing. The
tray (`11`) is glued on the lid, inside its engraved outline. The charger
board slides in behind the battery, socket to the back; the wires of the
battery pass through the gap of the wall between them, the wires to the board
over the right wall of the pocket, lowered there. The booster is fixed beside
it with double-sided tape. There is no main switch.

### 3.6 Sound: beep or voice

- **Passive buzzer** (piezo without oscillator), `buzzer` package: it beeps at
  the end of a timer, for the reminders and for each result. GPIO3 on the
  Freenove, GPIO43 (D6) on the XIAO.
- **Speaker**, `speaker` package, instead of the buzzer: a MAX98357A I2S
  amplifier and a small speaker (4 or 8 ohms, 28 mm). The device becomes a
  media player of Home Assistant, which can make it say "Iodine is ready for
  the measurement" (§7).
- **Voice without Home Assistant**, `voice-fr` and `voice-en` packages: the
  same speaker, with sentences kept in the firmware.

Buzzer or speaker: one or the other. On the Freenove the amplifier uses the
pins of the memory card slot: speaker **or** card.

**CAD**: `deck_sound` = 1 (12 mm buzzer) or 2 (28 mm speaker): a ring under
the top of the deck, behind holes.

### 3.7 State LED

One addressable RGB LED tells the state from a distance (the colours are in
§6), `led-rgb` package. The Freenove has one on the board (GPIO48), but it is
hidden under the deck: to see it, wire one in the hole of the panel. On the
XIAO: GPIO44 (D7).

The hole of the panel is 5.2 mm wide (`led_d`): it is made for a **5 mm
through-hole** addressable LED (PL9823, APA106), pushed in from below. A
WS2812B pixel on its small round board (about 10 mm), glued under the hole,
works too. A stick of 8 LEDs (51 x 10 mm) is too long for the default panel:
22 mm are left between the screen and the third button.

**Wiring**: 5 V, GND, and the data input (DIN) on the pin.

**Colour order**: `rgb_led_order: RGB` for a 5 mm through-hole LED; `GRB`,
the default, for a WS2812. With the wrong order red and green are swapped: an
`ok` result would light up red.

**CAD**: `deck_leds` = 0, 1 or 3 holes.

### 3.8 Memory card

With a micro-SD card (FAT32) the device keeps the photos of every calibration
and the last measurements of each test (§6). On the Freenove it goes in the
slot of the board (`sd-card-freenove` package); on the XIAO, in the slot of
the Sense expansion board (`sd-card-xiao` package).

### 3.9 Pins and what does not go together

Default pins; each one changes with a substitution (`light_pin`,
`button_a_pin`, `sled_pin`, `battery_pin`...), see §4.

| Function | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Light | GPIO14 | GPIO1 (D0) |
| Screen SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Button A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Knob A / B (its push button is button A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Sled switch | GPIO42 (the pin of button C) | GPIO4 (the pin of button C) |
| Buzzer | GPIO3 | GPIO43 (D6) |
| RGB LED | GPIO48 (on the board) | GPIO44 (D7) |
| Battery sense | GPIO2 | GPIO9 (D10) |
| I2S amplifier LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Memory card | slot of the board: GPIO38 / 39 / 40 | expansion board: GPIO7 / 8 / 9 / 21 |

What does not go together:

- the sled switch and a third button (same pin), unless the switch gets
  another pin;
- sled switch and knob: the B contact of the knob is on that same pin. Give
  the sled switch another one with `sled_pin`, for instance the pin of the
  battery sense when the battery level is not measured (GPIO2 on the
  Freenove; GPIO9 on the XIAO, which the memory card takes too);
- buzzer and speaker;
- on the Freenove, speaker and memory card (same pins);
- on the XIAO the memory card takes D8 to D10: no speaker and no battery
  sense on these pins.

ESPHome warns that GPIO3 (the buzzer of the Freenove) is a strapping pin:
harmless for an output that idles low.

### 3.10 Parts list, with references

For the main board (`deck_power` = 2), see its own list: [**Parts list**](parts.md).

References noted in December 2026. Unbranded parts (screens, charger modules,
strips) change from one seller to the next: check their sizes before
printing. None has been tried with the device yet.

**Minimal build**

| Part | Reference | Qty | Notes |
|---|---|---|---|
| Camera board | Freenove ESP32-S3-WROOM CAM, ref. **FNK0085**; or Seeed Studio XIAO ESP32S3 Sense, ref. **113991115** | 1 | The 16 MB variant of the Freenove (FNK0085B) works too. The XIAO Sense comes with its camera and micro-SD board; its sensor is an OV2640 or an OV3660 depending on the batch |
| LED strip | white **5 V** COB ("FCOB") strip, 320 LEDs/m, CRI 90 or more, 4000 K, 8 mm wide; for instance SuperLightingLED FSLDRCOB-5V | 20 cm | four pieces of 5 cm |
| MOSFET | **IRLZ44N** (TO-220 package); or a ready-to-wire "dual AOD4184" module (34 x 17 mm), switched with 3.3 V | 1 | no IRF520 module |
| Resistors | 220 Ω and 10 kΩ, 1/4 W | 1 + 1 | with the IRLZ44N |
| Grey witnesses | 18 % neutral grey card (photographer's card) | 2 squares of 20 mm | |
| Filament | matte black for the hood, the sled and the hat; matte white for the plates; natural or white for the 0.8 mm diffuser | | PLA or PETG |
| Power | 5 V USB charger, 1 A or more, and its USB-C cable | 1 | |
| Board holder | M3 x 8 self-tapping screws; 1.75 mm filament | 2 screws, 2 bits of 6 mm | the clamp of the Freenove board; the locating pins of the holder |

**Options**

| Option | Part | Reference | Qty |
|---|---|---|---|
| Sled switch | reed switch | **MKA-14103**, 10-15 AT class; or Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | magnet | neodymium N35, disc of 10 x 2 mm | 1 |
| Top deck | panel screws | M3 x 8 self-tapping | 4 |
| Screen | I2C OLED module with 4 pins | 0.96" SSD1306 128x64; or 0.91" SSD1306 128x32; or 1.3" SH1106 128x64 | 1 |
| Buttons | keyboard switches | Cherry MX or compatible (Gateron, Kailh), plate mount, with their key caps | 1 to 3 |
| | or round push buttons | **PBS-33B** (12 mm hole) | 1 to 3 |
| | or knob | EC11 encoder, or KY-040 module (nutted on the panel, `deck_button_type` = 3) | 1 |
| Battery | battery | **103450** LiPo, 3.7 V, 2000 mAh, with protection circuit; for instance Jauch LP103450JH+PCM+PTC | 1 |
| | charger (Freenove) | **TP4056 USB-C module with protection** (TC4056A and DW01A chips), 28 x 17.5 mm: its socket is the port of the device | 1 |
| | 5 V booster | **MT3608** module with a USB-C input, 30 x 17.5 mm (to be set), or a fixed 5 V booster of 1 A or more | 1 |
| | panel socket | **snap-in USB-C female socket, 2 wires** (13.5 x 5.45 mm hole, 17.7 x 9.4 mm flange) (only with `usbc_panel` = 1) | 1 |
| | instead of the MOSFET | **1-channel 5 V relay board** with a hole in each corner (JQC3F-05VDC-C relay, S + - pins); or the slim one with an optocoupler (SRD-05VDC-SL-C, 35.2 x 16.2 mm, V G T pins, `relay_holes` = 2) | 1 |
| | divider | 100 kΩ resistors | 2 |
| Sound | buzzer | TDK **PS1240P02BT**: passive piezo of 12.2 x 6.5 mm, wired straight to the pin | 1 |
| | or "12085" buzzer | passive magnetic buzzer of 12 x 8.5 mm, with an S8050 or 2N2222 transistor, 1 kΩ and a 1N4148 diode | 1 |
| | or amplifier and speaker | **MAX98357A** I2S amplifier (Adafruit 3006) and a 28 mm, 8 Ω, 2 W speaker | 1 + 1 |
| State LED | 5 mm addressable LED | **PL9823-F5** or **APA106-F5** (with `rgb_led_order: RGB`) | 1 |
| Memory card | micro-SD | 32 GB at most, formatted in FAT32 | 1 |

Two traps: passive electromagnetic buzzers of 16 Ω (often marked "12085")
draw too much for a pin, they need a transistor; and a battery without
protection circuit must not be used.

## 4. Installing the firmware

**Ready-made image.** The releases carry four images (`freenove-oled096`,
`freenove-oled091`, `xiao-oled096`, `xiao-oled091`), each with screen, three
buttons and buzzer (plus the state LED and the memory card on the Freenove). What is not wired is
ignored.

1. Plug the board in USB, open <https://web.esphome.io> (Chrome or Edge),
   *Connect*, *Install*, pick `reef-colorimeter-<image>.factory.bin`.
2. Give it your Wi-Fi from that page, or skip: the device then opens its
   hotspot `reef-colorimeter-xxxxxx` and its page is at <http://192.168.4.1>.
3. Home Assistant discovers it; the ESPHome dashboard offers to *adopt* it and
   writes the YAML below.

**Your own YAML.** Copy [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
and keep the lines of what you wired. The packages of the options are
described in §3. Each one is a short commented file of `esphome/packages/`:
open one to see what the option does and to change it (melodies, press
durations, LED colours...).

## 5. First setup

Open the page of the device: `http://<its address>/`.

**Station** (once). Put the white vial plate in the chamber. Take a photo,
then place on it the circle of the vial, the white zone and the reference
patches (the grey witnesses). The exposure button searches the camera setting
that puts the white zone at the right level and locks it for every later
picture. Save.
*Clear the exposure* forgets it, to start again.

**Calibration** (once per test; again about once a year, or when the light
changed). Pick the test, slide in the calibration plate with the card of the
kit and photograph it; fit the frame on the card (the swatches are placed from
the catalog, adjust if needed) and read the colours; put the **empty** vial
plate back and photograph it. Optional: vials of known value replace the
printed card.

**Settings.** The reeftank aquarium, automatic sending, reaction times,
reminders, sounds. The buttons and the small screen are reproduced there, to
try them before wiring.

## 6. Daily use

### Reaction timers

Each test has its waiting time between the last reagent and the reading (from
the catalog; put your own in *Settings*). Start the timer of a test when you
add its last reagent. Several run at once:

> I prepare iodine (20 min) and start its timer. A minute later I prepare
> nitrate (9 min) and start its timer. At 10 min the device beeps: **NO3
> ready**. It goes in the chamber first. At 20 min: **I ready**.

When a reaction is finished the device beeps, the LED pulses yellow, the
screen and the card show the test and select it. Left unread, it reminds every
minute (five times by default).

![Timers](../img/page-timers.png)

### Measurement and recognition of the test

Pick the test, or leave **AUTO**: the vial is read on every calibrated chart
and the device keeps the tests its colour fits.

- One possible test (the orange of iodine): that one.
- Several tests of the same hue (a light purple is nitrite **or** nitrate): if
  the vial of only one of them was waiting on its timer, it is that one.
  Otherwise the device **asks**: it lists the possible tests with the value
  each would give.
- No chart fits: the closest is reported as an error and nothing is sent.

Each result is `ok`, `warning` or `error`; by default only `ok` is sent.

### Three safeguards

- **Empty chamber.** At each calibration the device remembers what the plate
  looks like without a vial. A measurement that finds the same answers "no
  vial" instead of a value (*Empty chamber* setting, 0 to switch it off).
- **Reaction finished?** With *Read again after* (30 s for instance) the
  colour is read a second time: the value is the second reading, and a colour
  that moved in between turns the result into a `warning` ("the colour is
  still changing"), not sent. Off by default: it makes the measurement that
  much longer.
- **Sled switch** (option of §3.1). No measurement with the sled open.
  When it closes on a vial that was waiting on its timer, the measurement
  starts by itself (*Measure when the sled closes*: never, when a vial is
  ready, each time).

### Memory card

With a micro-SD card (option of §3.8) the device keeps on it the photos
of **every calibration** (the card of the kit, the empty plate) with its file,
and the **last measurements of each test** (20 by default) with their photo
and the whole detail of the reading. See them in the *Debug* tab of the page,
or read the card on a computer (`reef-colorimeter/measurements/<test>/`,
`.../calibrations/<test>/`). Without a card nothing changes: the flash keeps
what the device needs, and the last 10 measurements of all tests.

### Screen and buttons

| | 1 button | 2 buttons | 3 buttons | knob |
|---|---|---|---|---|
| Next test | short press | A short | A short | turn |
| Previous test | | | A long | turn |
| Measure / confirm | long press (0.7 s) | B short | B short | press |
| Start / stop the timer of the test shown | double press | B long | C | long press |
| Back (drop a question, dismiss a ready vial, back to AUTO) | 3 s | A long | B long | 3 s |

**After a result**, once Home Assistant has answered (a second or two, see
[Recording the values, assisted dosing](#recording-the-values-assisted-dosing)),
the screen adds the trend against the value before: `ppb -10 (60)` reads
"10 lower than the 60 of last time". When a dosing pump proposes another dose,
the bottom line says `OK: dose 2.1>2.5`. **OK** then opens the question (the
pump, the dose it would take); **OK again applies it**. Any other button, or
two minutes without an answer, leaves the pump as it is: the proposal stays
pending in Home Assistant. With nothing to answer (`dose 2.1 confirmed`,
`suspect: test again`, or no pump on that chemistry), any button acknowledges
the result as before.

State LED: off, nothing to do; blue, measuring; pulsing yellow, a vial is
ready; pulsing purple, a question: which test? or apply this dose?; green,
orange, red: result `ok`, `warning`, `error`.

![How the screens follow each other](../img/screen-flow.svg)

*How the screens follow each other (with the knob; see the table above for buttons).*

### The menu

The list of tests ends with **MENU**; **OK** opens it. In the menu:

| | 1 button | 2 buttons | 3 buttons | knob |
|---|---|---|---|---|
| Next / previous line | short press | A short | A short / A long | turn |
| Open, do | long press (0.7 s) | B short | B short | press |
| One level up | double press | B long | C | long press |
| Leave the menu | 3 s | A long | B long | 3 s |

It closes by itself after a minute without a button.

With the knob, the lists stop at the first and the last line; with buttons they
start again.

![Map of the menu](../img/menu-map.svg)

*Pages of the menu. Green: does it and leaves the menu. Orange: does it and stays. Grey: only shown. `*`: with the `sleep` or `battery` package. `< Back` goes up one level.*

![Pages of the menu](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, then the tests (grouped by brand above 5)
├─ Timers         running ones (OK = cancel), Start... to start one
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  age of the calibration, ! after a year
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       version, Restart
└─ Power off      deep sleep, once confirmed (sleep / battery)
```

*My tests* takes a test out of the buttons and the menu without touching its
calibration; the page sets it too (*Settings*, column *On the device*).
*Results > Send waiting* sends at once the values waiting for Home Assistant,
*Dose to confirm* opens the question of the pump again. A calibration places
the swatches on a photo: the menu only gives the address of the page. *Sleep
after* and *Power off* are there only with the `sleep` or `battery`
package.

## 7. Home Assistant

**Entities**: last value, last result, status, reaction timers, waiting
values, *Measure* button, chamber camera, chamber light (plus LED, battery,
voice, firmware update with their options).

With the `sleep` or `battery` package, the *Power off* button puts the device
to sleep at once, without asking: running timers are lost. It does nothing
during a measurement. Asleep, the device is off the network: only button A (the
push of the knob) wakes it up, not Home Assistant.

Two settings of the `sleep` package are there too: *Automatic sleep* (off: the
device only sleeps when asked) and *Sleep after*, 1 to 120 minutes without any
activity. They follow the menu and the page.

The *Status* sensor goes to `sleeping` just before the deep sleep and keeps this
value until the device is back; a device that disappears without going to sleep
(no more power) becomes *unavailable*.

**Actions** (`esphome.<name>_...`): `measure` (test: an id, `auto`, or empty
for the selected test), `timer_start` (test, seconds: 0 = the time of the
test), `timer_cancel`, `choose`, `discard`, `send_waiting`, `power_off`, `dose_answer`
(advice: the id of a proposed dose as `get_state` gives it; apply: true to set
it on the pump, false to leave it pending), `get_state`.

**Events**: `esphome.reef_colorimeter_measurement` (test, parameter, value,
unit, status, time) and `esphome.reef_colorimeter_timer` (event: started /
finished / reminder, test, label, name).

### Lovelace card

![Card](../img/card-timers.png)

Click this button to open the card in the **Marketplace** of your Home Assistant, then
*Install*, and reload the page:

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Before Home Assistant 2026.11, the same button opens HACS. As a custom
repository, the card needs a GitHub account linked to the Marketplace.

By hand: copy `dist/reef-colorimeter-card.js` to `config/www/`, add
`/local/reef-colorimeter-card.js` as a dashboard resource (JavaScript module).

The card finds the colorimeters of Home Assistant by itself: their name, their
page and their status sensor. With several, it shows a list; to keep it on one
of them, choose it in the editor of the card, or in YAML:

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # optional
```

It shows the timers, starts the measurement, asks when two tests have the same
colour, and shows the last result with its trend and the dose a pump proposes
from it (*Apply* / *Not now*, see below).

The ⏻ button at the top puts the device to sleep, once confirmed (package
`sleep` or `battery`).

**Station and calibration from the card.** The ◎ button (or *Set up*, *Calibrate*
while something is missing) opens these two screens of the page in a window.
They go through Home Assistant: this works over HTTPS and away from home, and
does not ask for the password of the page.

![The dose proposed, on the card](../img/card-dose.png)

### Recording the values, assisted dosing

Each value is recorded with `reeftank.water_test` (aquarium, parameter, value,
date of the measurement): set the aquarium in the YAML (`aquarium:`) or in
*Settings*. The chemistry sensor of reeftank is where other integrations read
the last test.

**The answer comes back to the device.** In the same call, reeftank tells how
the value compares with the one before, and asks the dosing pumps of that
aquarium what they make of it: a ReefDose head (redsea integration) or a
Reefdoser EVO channel (aquamedic integration), or a Chihiros head (reeftank integration), in **assisted dosing** on that
chemistry works out its dose again with the new value. The screen, the page
and the Lovelace card then show:

- the **trend**: how much the value moved, up or down, and from which value
  (with its date on the page);
- for each pump, its **current dose and the one it proposes** (for instance
  2.1 → 2.5 mL a day), with a note when the change was capped by the pump's
  own limit (20 % by default);
- or **dose confirmed** when the current dose is the right one, or **test
  again** when the value does not fit what the pump's history predicts: no
  dose is proposed on a doubtful value.

![The dose proposed, on the page](../img/page-dose.png)

**Yes or no.** Nothing is changed on a pump without your answer:

- **yes** (*Apply* on the page or the card, OK twice on the device): the dose
  is set on the pump through `reeftank.dose_apply`, and the device tells
  whether the pump took it;
- **no** (*Not now*, any other button, or no answer): nothing is sent. The
  proposal stays pending in Home Assistant, where the pump's own *Apply
  proposed dose* button still works, and *Apply after all* stays on the page
  and the card until the next measurement of that chemistry.

A proposal that is no longer the current one (a newer test recorded
meanwhile, another dose set on the pump) is refused when you accept it:
nothing is applied and the device says so. Measure again, or look at the pump
in Home Assistant.

What it takes: the reeftank, redsea and aquamedic integrations in a version
that has the dose advice (`reeftank.dose_advice` in *Developer tools >
Actions*); the pump placed in the reeftank aquarium, in *assisted dosing* on
the chemistry, with its potency and the water volume known; and, as for
recording the values, the device allowed to perform Home Assistant actions
(an option of the device in the ESPHome integration). With an older reeftank
the value is still recorded, without trend from Home Assistant nor dose.

Without Home Assistant, the device compares with the last value it kept
itself for that parameter (the page says so); the values wait and are sent on
reconnection, and the dose is asked then for the last one.

For any other destination, an automation on the
`esphome.reef_colorimeter_measurement` event calls the action you want (for
instance `redsea.record_measurement`). In the YAML, the `on_dose` trigger of
the component tells what a pump answered and what became of a proposal (a
beep, a spoken sentence: see `esphome/README.md`).

### Voice

With the `speaker` package the device is a media player of Home Assistant.
The blueprint `homeassistant/reef_colorimeter_voice.yaml` says the sentence of
your choice ("Iodine is ready for the measurement") at the end of each timer,
with any text-to-speech, on any speaker: the one of the device, or a smart
speaker in the room if the device only has a buzzer.

Without Home Assistant, the `voice-fr` and `voice-en` packages do the same
with sentences kept in the firmware ("Nitrate is ready for the measurement"),
one per usual parameter. The voice is a free synthesiser, rather mechanical:
`tools/make_voice.py` makes them again, and the files of `esphome/voice/` can
be replaced with your own.

### MQTT

The `mqtt` package also publishes results (`<name>/measurement`) and timers
(`<name>/timer`).

## 8. Known limits

- Never tried on hardware: the colour order of the JPEG decoder (*Swap red and
  blue* in Settings if the colours read are wrong), the locked exposure, button
  timings, sound and the I2S amplifier are to be validated. The `speaker`
  package and the other options of `test-all-options` were validated by
  ESPHome, not compiled.
- Chart areas and reaction times of the catalog (iodine 20 min, nitrate 9 min)
  are flagged "not verified"; nitrite has no time in the catalog: set yours.
- The empty-chamber threshold, the memory card, the sled switch and the
  recorded voice have never seen hardware either.
- The pockets of the reed switch, of the magnet and of the charger board are
  drawn from the usual sizes of these parts, without having them in hand:
  measure yours before printing.
- The board holder follows the sizes measured on one Freenove board; those of
  the camera (height of its square base, diameter of its round part) were read
  from photos. It has not been printed yet: expect to adjust it after a first
  try.
- Trend and proposed dose: checked with the real code of the three
  integrations in a test Home Assistant (a value recorded, the ReefDose head
  and the Reefdoser channel answering, the dose set on a simulated pump) and
  with the simulated device for the page and the card; the firmware side
  compiles but has never talked to a real Home Assistant, and no dose was ever
  set on a real pump this way. Check the first ones on the pump.
- The page has no password by default (`username` / `password` under
  `reef_colorimeter:`). Anyone who can open it can accept a proposed dose.

## 9. Development

```
make -C test/host                    # colour reading, timers, buttons, simulated chamber
python3 tools/mock_device.py         # pretend device: the page on http://127.0.0.1:8765
python3 test/page/test_page.py       # the page in a browser (Playwright)
python3 test/page/test_card.py       # the Lovelace card, same
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # the assembly and use video (with Home Assistant and assisted dosing), one file per language (after freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
