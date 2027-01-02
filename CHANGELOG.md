# Changelog

## 0.4.0 - not released

- **3D view of the main board: even zoom.** The wheel jumped from the whole
  board to the closest view in a browser shown below 100 %. It now moves in
  steps of about 20 % towards the pointer, and two buttons go from 50 % to
  800 %, with the value shown.

- **FreeCAD model with the main board in place**:
  `cad/reef_colorimeter_chamber_main_board.FCStd` (`deck_power` = 2).

- **Parts list of the main board in the 8 languages** (`doc/*/parts*.md`), by
  family, linked from the READMEs and the guides. Made by `pcb/parts_list.py`,
  which stops if it differs from the list of the board.

- **3D view of the main board in the documentation.** `doc/3d/main-board.html`,
  one page that works without network (English, or French in a French
  browser), and an animated picture in the READMEs. Made by `tools/board_3d/`.

- **Panel for the screen and the knob.** The 0.96" screen board (GM009605,
  24.7 x 27 mm) is screwed by its four holes (20 x 22 mm apart, M2 x 4) on
  posts as high as its glass, the glass against the panel. New
  `deck_button_type` = 3 (default): one EC11 rotary encoder nutted in a 7.4 mm
  hole, a ring under the panel for its anti-rotation lug. Four more panels in
  `cad/exports/stl/panels/` (`panel_*_knob.stl`), a picture
  (`doc/img/panel-knob.png`), and a check that the encoder and the screen
  board touch nothing inside the deck.
- **Hat: the charger's own USB-C is the port again.** The charger board
  (TP4056, measured 28 x 17.5 mm) lies behind the battery, its socket
  sticking out about 0.5 mm past the back face of the hat, in a notch of the
  deck: no more USB-C panel socket to wire (option `usbc_panel` = 1 brings
  it back, part `13`). The step-up frame follows the measured MT3608 board
  with a USB-C input (30 x 17.5 mm; input on the left, towards the charger,
  trimmer towards the back, `boost_gap` keeps the duct 4 mm away from its
  screw). The relay mount takes a 1-channel board with a hole in each corner
  (JQC3F relay, `relay_holes` = 4: four posts and their pegs); its sizes are
  estimated from a photo, to be measured. The slim board with optocoupler is
  `relay_holes` = 2. Checked by `validate_chamber.py` (the charger socket
  reaches the back face and a plug reaches it), pictures and guide updated.

- **Fix: endless restarts on the first start.** Formatting the empty storage
  partition (2 MB, about 20 s) ran under the task watchdog (5 s): the device
  restarted during the format, formatted again at the next start, and ended
  in safe mode (no API, no page). The loop task is now taken off the watchdog
  for the format, which happens once.

- **Level of the battery** on the screen (blinks when nearly empty), in the menu
  (Settings > System), on the card and on the LED, from the real curve of a
  Li-ion cell instead of a straight line. First value right at start.
- New package `main-board.yaml`: the power side of the main board in one line.
- **One main board** (`pcb/`): routed, with its Gerber files and parts list. It
  carries the camera board, the screen, the knob, the charger and the step-up
  (soldered on pins), the power switch, the light switch and the buzzer. Never
  made yet. The former board had a row of the camera board shifted by one pin:
  do not use it.
- **Case for the main board** (`cad/exports/power-board/`): new deck, panel and
  socle; the USB-C panel socket is gone, the charger is the port.
- **Real power off** (new package `power-latch.yaml`, to add to `sleep.yaml` or
  `battery.yaml`): with a small circuit, the device cuts its own supply instead
  of sleeping. Experimental: not tried on a real circuit yet.
- **Home Assistant knows when the device sleeps**: the *Status* sensor says
  `sleeping` instead of `idle`. The card shows it at once, and no longer asks
  anything from a device that is asleep or unavailable.
- **Drawings of the menu in the guides**: its pages, and how the screens follow each
  other (`tools/render_menu_map.py`).
- **Fix: the battery was empty in less than two days of sleep.** The camera was
  left on: it is now put in standby before the deep sleep (OV2640, OV3660 and
  OV5640).
- **The lists stop at their ends with the knob**, in the menu and on the home
  screen, instead of starting again (new inputs `down` and `up`). With buttons
  they still start again: it is the only way back with one or two.
- **Fix: the knob seemed to skip clicks when turned fast.** The screen was only
  drawn twice a second: it now follows each click. The position of the knob is no
  longer saved in the flash, clicks were lost during the writing.
- **Fix: the device restarted when setting the exposure** with a large white
  zone (or reading any large area): the pixels did not fit in the internal
  memory, they now go to the PSRAM.
- **The saved exposure can be cleared** (*Station > Clear the exposure*).
- **Station and calibration from the Lovelace card.** The card opens these two
  screens of the page in a window, relayed by Home Assistant (new actions
  `page_request` and `page_read`): it works over HTTPS and away from home. Whoever
  may run actions in Home Assistant can use them, the password of the page is not
  asked. Needs the firmware and the card of the same version.
- **Fix: the station and the calibration did not open from the card** ("Invalid
  JSON response"): ESPHome cuts the answer of an action at 5 KB, the pages come
  by smaller pieces, one at a time, asked again when the device drops one. The state for the card is lighter too.
- **Automatic sleep from Home Assistant**: a switch (*Automatic sleep*) and a
  number (*Sleep after*, 1 to 120 min), in step with the menu and the page.
- **The Lovelace card finds the colorimeters by itself**: nothing to configure
  with one device, a list on the card with several, and an editor to choose one.
  The link to the page and the status sensor are found too. Existing
  configurations keep working.
- **Lovelace card: power off, and installation from the Marketplace.** The ⏻ button puts the
  device to sleep, once confirmed (new action `esphome.<device>_power_off`).
  The card says when the device is asleep, instead of showing its last state.
  The file moves from `lovelace/` to `dist/`, with a `hacs.json`; the guides
  have a button that opens it in the Marketplace (HACS before 2026.11).
- ***Power off* button in Home Assistant** (packages `sleep` and `battery`):
  deep sleep at once, except during a measurement. Only button A, or the push
  of the knob, wakes the device up.
- **Fix: the status LED stayed lit after Power off.** The "SLEEP" screen counted
  as a result: the RGB LED took the colour of the last one (red when there was
  none) and kept it during the deep sleep. It now goes off first. The pin of the
  light relay is also held at its "off" level while asleep.
- **Version of the firmware in the title of the menu** (`MENU v0.4.0`), besides
  *Settings > System*.
- **Menu on the screen.** The list of tests ends with MENU: Measure (Auto and
  the tests, grouped by brand above five), Timers (running ones, cancel, start
  one), Results (send the values waiting for Home Assistant, the dose to
  confirm, last value of each test), Settings (My tests, age of each
  calibration, sound, sleep after, network, version and restart), Power off.
  Same inputs as before (next, previous, ok, timer, back): made for the
  rotary encoder (turn, press, long press = one level up, hold = leave), and
  usable with one to three buttons. Closes after a minute; texts in English;
  pictures in `doc/img/screen-menu.png` (`tools/render_screens.py`).
- **My tests**: tests left out of the buttons and of the menu (setting
  `hidden_tests`), from the menu or from the page (column *On the device*).
- **Deep sleep** in its own package, `sleep.yaml` (included by
  `battery.yaml`): *Power off* in the menu (confirmed, running timers are
  lost), sleep after an idle time changed from the menu or the page (setting
  `sleep_after_s`, the YAML's `sleep_after` until then), and when the cell is
  empty (`battery_empty`). The component gets `sleep_after`, the `on_sleep`
  trigger and the `reef_colorimeter.power_off` action; the screen is switched
  off before sleeping (an OLED keeps its picture otherwise). Button A, the
  push of the encoder, wakes the device up.

- Firmware: builds again with ESPHome 2026.12, whose Home Assistant action
  answer is registered after sending, with whether the action left (the CI
  failed on every image); 2026.11 keeps the former call.
- Documentation in the ReefTech format: README with badges and the shared
  "Related projects" block, in eight languages (`doc/<language>/README.<language>.md`);
  the guide moves from `docs/` to `doc/` and is translated into German,
  Spanish, Italian, Dutch, Polish and Portuguese (`doc/<language>/guide.<language>.md`);
  pictures in `doc/img`, with the video as an animated WebP that plays by itself
  (French and English captions, made by `tools/video/make_video.py`),
  shown in the README and the guides; project icon `icon.png`.
- Video: a Home Assistant part after the three readings (2 minutes in all):
  the results go over Wi-Fi to reeftank with their trend, then a ReefDose head
  (answered with OK twice on the device) and a Reefdoser EVO channel (answered
  from the card) take the dose they propose. Card, pump and values are drawn
  for the video, with the made-up figures of the test device.
- **Trend and proposed dose.** A value recorded in Home Assistant comes back
  with how it compares with the one before and with the dose each dosing pump
  in assisted dosing proposes from it (ReefDose of the redsea integration,
  Reefdoser EVO of the aquamedic integration): the device asks
  `reeftank.water_test` for its response. Shown on the screen (`ppb -10 (60)`,
  `OK: dose 2.1>2.5`), on the page and on the Lovelace card; also "dose
  confirmed" and "test again" when the pump finds the value suspect.
- **Yes or no before a pump is touched.** OK on the result opens the question,
  OK again applies the dose (`reeftank.dose_apply`); any other button, or no
  answer, changes nothing and leaves the proposal pending in Home Assistant.
  *Apply* / *Not now* on the page and the card, *Apply after all* afterwards.
  A proposal that is no longer the current one is refused and said so.
- Without Home Assistant the device tells the trend from the last value it
  kept itself; when the waiting values are sent, the dose is asked for the
  last one.
- With a reeftank that cannot answer yet, the value is recorded as before.
- New: action `reef_colorimeter.answer_dose` and API action `dose_answer`,
  trigger `on_dose`, state `confirm` (pulsing purple on the LED), `advice` and
  `result.trend` in the state of the device, `POST /api/advice`.
- Needs the reeftank, redsea and aquamedic integrations in a version with the
  dose advice.
- **Fix, knob (`encoder` package):** one click of an EC11 moved four tests
  (four steps were counted for each cycle of the contacts). One step a click
  now, with `encoder_resolution` for the encoders that do half a cycle a
  click. Wiring of the knob and its clash with the sled switch (same pin as
  its B contact) are in the guide.
- **Printed parts, power and light on the lid** (`deck_power` = 1, default):
  a mount for a snap-in USB-C panel socket in the back face (`13`, printed on
  its back), through which everything is powered and charged; a frame for the
  MT3608 step-up (`14`); a tray for a 5 V relay board with optocoupler, to
  switch the light (`15`); one cable duct with retaining tabs between them
  (`16`). Each is glued inside an outline engraved in the lid. The deck has a
  notch for the flange of the socket instead of the charger port; the buzzer
  moves 10 mm to the right (`sound_x` = 20).
- Printed parts: the wires of the LED strip go up through a hole in the lid,
  behind the relay (`led_cable` = 1), instead of the hole in the back wall of
  the hat.
- **Power board** (`pcb/`, new): a carrier that plugs on the pins of the
  Freenove board, through-hole parts only: the TP4056 USB-C charger and
  MT3608 step-up modules laid on it, a power path of two 1N5819, the IRLZ44N
  of the light, the PN2222A of the buzzer, the divider of the battery level
  the buzzer itself (under the sound holes of the deck, which loses its ring
  in this version) and the connectors. 88 x 66 mm, reaching over the battery. KiCad 7 project generated by
  `pcb/generate_pcb.py`, for EasyEDA Pro or KiCad; parts placed, not routed.
  In the CAD model it is `deck_power` = 2, on a socle of four posts (`17`);
  its parts are in `cad/exports/power-board/`.
- Firmware: package `light-relay`, the light through a relay board (on/off,
  `light_relay_inverted` for boards that switch on low).
- **Printed parts, board holder for the Freenove board** (`08`, and the new
  clamp `12`), from the sizes of a real board. The board lies camera down on
  two faces (shield of the module, USB sockets); the camera, loose on its
  ribbon, sits in a pocket that puts the lens on the axis; the antenna end
  goes under two hooks, the board is folded down between four stops, a clamp
  with two M3 x 8 screws presses on its USB end. Pins, memory card and both
  USB sockets stay free. The old holder was a rim of a placeholder size that
  held nothing. No holder for the XIAO yet.
- Printed parts, lid: the outline of the board holder and of the battery tray
  is engraved in it, two blind holes take locating pins (bits of 1.75 mm
  filament) for the holder; the hole under the camera is 12.5 mm.
- Printed parts, battery: the pocket of the charger board moves behind the
  battery (the camera board and its USB plugs take the place beside it), the
  charger port moves with it along the back wall; the cable notch of the deck
  is 28 mm wide, for either USB socket of the board.
- FreeCAD model: the board and its camera are drawn in place for reference
  (`RefBoard`, `RefCamera`, not printed). `validate_chamber.py` checks the
  holder with them: board seated and held in every direction, camera on its
  seat, a plug in each socket, and the board put in by sliding it under the
  hooks and folding it down.

## 0.3.0 - not released

- **Fix: nothing could be saved.** ESPHome builds leave out the directory
  functions of the file layer (stat, unlink, rename, opendir); the component
  now asks for them. The 0.2.0 images could not write the station, the
  calibrations or the settings.
- Memory card (Freenove slot, XIAO expansion board): the photos of every
  calibration and the last measurements of each test, with their photo and
  trace; shown in the Debug tab of the page.
- Empty chamber: a measurement without a vial answers "no vial" instead of a
  value.
- Optional second reading a few seconds later: a colour that still moves
  gives a warning.
- Sled switch: no measurement with the sled open; closing the sled on a vial
  that is ready starts the measurement.
- Voice without Home Assistant: spoken sentences kept in the firmware
  (`voice-fr`, `voice-en`).
- The state of the device is answered by the page while a measurement runs.
- Freenove: the buzzer moves to GPIO3, the memory card slot keeps its pins.
- Assembly video drawn from the FreeCAD model (`tools/video`), with French or
  English captions; several languages are drawn in one pass.
- Printed parts, sled switch: a pocket for a glass reed switch in the back
  wall of the hood, a groove for its wires up to the deck, a pocket for the
  magnet under the sled floor (`sled_switch`).
- Printed parts, battery: the tray gets a pocket for the charger board, in
  front of the notch of the deck; `deck_battery` = 2 gives the tray alone,
  for a board with its own charger.
- Printed parts, control panel: the LED hole moves 4 mm towards the buttons.
  With the 0.91" screen it touched the frame of the screen: the generator
  refused that combination, and the ready-made 0.91" panels had the defect.
  The ready-made panels now go through the same test.
- State LED: the order of the colours is a substitution (`rgb_led_order`).
  The 5 mm through-hole LEDs the panel is made for (PL9823, APA106) take RGB,
  not the GRB of a WS2812: red and green were swapped with them.
  `rgb_led_count` for several LEDs in a row.
- Light: four pieces of 5 cm of white COB strip, one per wall of the frame,
  instead of the whole perimeter (about 0.3 A instead of 0.8 A); the wiring
  of its MOSFET; why addressable RGB LEDs are not used for it. On battery the
  XIAO gives no 5 V: the light needs a booster.
- Guide: parts list with references (§3.10): boards, LED strip, MOSFET, reed
  switch, screens, buttons, battery, charger, booster, buzzer, amplifier, LED.
- Guide: the minimal build first, then one section per option (sled switch,
  top deck, screen, buttons, battery and charging, sound, LED, memory card)
  with its parts, wiring, package and CAD option.

## 0.2.0 - not released

One repository for the chamber, the firmware, the card and the guide. The
firmware is now a regular ESPHome firmware with its own component, in place
of the Arduino firmware 0.1.

- Works alone (screen and 1 to 3 buttons, or a rotary encoder), portable (own
  hotspot and page) and with Home Assistant (native API, Lovelace card), at
  the same time.
- Reaction timers, several at once, with beeps, reminders, state LED and an
  event for a voice announcement from Home Assistant.
- Automatic recognition of the test narrows the list of possible tests
  instead of guessing: a vial waiting on its timer decides, otherwise the
  device asks.
- Values are recorded in reeftank with their date; they wait in the device
  while Home Assistant cannot be reached.
- Hardware options as ESPHome packages: 0.96", 0.91" and 1.3" screens,
  buttons, encoder, buzzer, I2S speaker, RGB LED, battery with deep sleep,
  MQTT, firmware updates.
- Top deck for the chamber: cover, control panels (each screen with 0 to 3
  buttons), buzzer or speaker seat, battery tray.
- Catalog: optional reaction time of a test (`reaction_time_s`).
- Host tests on a simulated chamber; browser tests of the page and of the
  card against a pretend device.

## 0.1.0

Arduino firmware (reef-colorimeter-firmware) and chamber 0.5
(reef-colorimeter-chamber), in their own repositories.
