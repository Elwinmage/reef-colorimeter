# Reef colorimeter

Reads the colorimetric water tests of a reef aquarium (nitrate, nitrite,
iodine...) in place of the eye: a 3D-printed chamber, an ESP32-S3 camera
board, an ESPHome firmware and a Home Assistant card.

![Chamber, cross-sections](docs/img/sections_default.png)

- The vial stands in a closed chamber, always under the same light. The colour
  chart of each kit is photographed once; grey patches seen in every picture
  correct the drift of the light.
- **Reaction timers**, several at once: the first vial ready is the first to
  read, the device beeps (or talks) and selects it.
- **Recognises the test** from the colour of the vial; when two tests share a
  hue (nitrite and nitrate), the timers tell them apart, or the device asks.
- Three safeguards: an empty chamber gives "no vial" instead of a value, an
  optional second reading tells a reaction that is not finished, and a switch
  on the sled refuses a measurement with the sled open (and starts it when
  the sled closes on a vial that is ready).
- With a **memory card**, the photos of every calibration and the last
  measurements of each test are kept, with their photo.
- Works **alone** (screen and buttons), **portable** (its own Wi-Fi and page,
  no Home Assistant) and with **Home Assistant** (entities, actions, card):
  the same firmware, at once. Values are recorded in the
  [reeftank](https://github.com/Elwinmage/ha-reeftank-component) integration;
  they wait in the device while Home Assistant is away.
- **Trend and dose.** A recorded value comes back with how it moved since the
  one before and with the dose each dosing pump in assisted dosing proposes
  from it ([redsea](https://github.com/Elwinmage/ha-reefbeat-component)
  ReefDose, [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component)
  Reefdoser EVO): "iodine 50 ppb, 10 lower; dose 2.1 → 2.5 mL a day". Yes sets
  it on the pump, no leaves it pending: on the screen, the page and the card.

> **Status: 0.4.0, not tried on hardware yet.** The firmware compiles for both
> boards and its logic is tested on a computer with a simulated chamber; no
> part has been printed. See the limits in the guide.

**Guide: [English](docs/en/guide.md) · [français](docs/fr/guide.md)**: the minimal build (the chamber, a
camera board and a light), then each option on its own: sled switch, screen, buttons,
battery, sound, state LED, memory card.

| | |
|---|---|
| ![Page of the device](docs/img/page-choose.png) | ![Small screen](docs/img/screen-096.png) ![Lovelace card](docs/img/card-timers.png) ![Top deck](docs/img/top-deck-exploded.png) |

## What is in this repository

```
cad/           the printed parts: FreeCAD model, generator, validation, STL/STEP   (cad/README.md)
esphome/       the firmware
  components/reef_colorimeter/   the ESPHome component (C++), its page (index.html)
  packages/    one YAML per board and per option: screen, buttons, buzzer, speaker, voice, LED,
               battery, memory card, sled switch, MQTT, light through a MOSFET or a relay
  voice/       spoken sentences for the voice packages
  builds/      the ready-made images of the releases
  reef-colorimeter.yaml          configuration to copy and adapt
lovelace/      the Home Assistant card
pcb/           power board (charger, 5 V, light, buzzer) that plugs on the camera board: KiCad project for EasyEDA, not routed yet (pcb/README.md)
homeassistant/ blueprint: say which vial is ready
docs/          the guide (en, fr) and its pictures
test/          host tests (simulated chamber) and browser tests of the page and of the card
tools/         pretend device for development, catalog snapshot, pictures of the documentation,
               spoken sentences (make_voice.py), assembly video (video/)
```

The tests it can read come from
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (water tests
that carry a colour chart); a snapshot is built in, the device refreshes it
once a day when it has a network.

## Licence

MIT, see [LICENSE](LICENSE). The DejaVu fonts in `cad/fonts` and
`esphome/fonts` have their own licence (`DejaVu-LICENSE.txt`).
