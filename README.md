# Reef colorimeter 🧪
> Part of the [**ReefTech Project Ecosystem**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/en/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> ReefTech is the aquarium side of [**ElwinTech**](https://elwinmage.github.io/elwintech/en/) — the whole house in Home Assistant, with its animated 3D view.
<p align="center">
  <img src="icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Supported Languages: <img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/fr/README.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/de/README.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/es/README.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/it/README.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/nl/README.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pl/README.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pt/README.pt.md)

Reads the colorimetric water tests of a reef aquarium (nitrate, nitrite,
iodine...) in place of the eye: a 3D-printed chamber, an ESP32-S3 camera
board, an ESPHome firmware and a Home Assistant card.

## 🎬 Video

![Building and using the colorimeter, 2 minutes](doc/img/video-en.webp)

Two minutes: the chamber assembled part by part, the calibration plates, three
vials read one after the other, then the results going over Wi-Fi to Home
Assistant and two dosing pumps taking the dose they propose. Also with
[French captions](doc/img/video-fr.webp).

## Features

![Chamber, cross-sections](doc/img/sections_default.png)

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
  Reefdoser EVO, reeftank Chihiros): "iodine 50 ppb, 10 lower; dose 2.1 → 2.5 mL a day". Yes sets
  it on the pump, no leaves it pending: on the screen, the page and the card.

> **Status: 0.4.0, not tried on hardware yet.** The firmware compiles for both
> boards and its logic is tested on a computer with a simulated chamber; no
> part has been printed. See the limits in the guide.

## The main board

![The main board](doc/img/main-board-3d.webp)

[**Parts list**](doc/en/parts.md): everything to buy for this board, by family, with the marks printed on it.

[**3D view to turn by hand**](doc/3d/main-board.html): download this page and open it in a browser; it works without network (views from above and below, exploded, in the case).

Everything on one board: the camera board plugs under it, the screen, the knob, the charger and the step-up stand on it. Gerber files, parts list and printed parts are in [`pcb/`](pcb/README.md) and `cad/exports/power-board/`. No board has been made yet.

| | |
|---|---|
| ![case](doc/img/power-board-case.png) | ![below](doc/img/power-board-3d-below.png) |

## Guide

**[The guide](doc/en/guide.md)**: the minimal build (the chamber, a camera
board and a light), then each option on its own: sled switch, screen, buttons,
battery, sound, state LED, memory card; the firmware, the first setup, daily
use and Home Assistant. Also in
[français](doc/fr/guide.fr.md) · [Deutsch](doc/de/guide.de.md) ·
[español](doc/es/guide.es.md) · [italiano](doc/it/guide.it.md) ·
[Nederlands](doc/nl/guide.nl.md) · [polski](doc/pl/guide.pl.md) ·
[português](doc/pt/guide.pt.md).

| | |
|---|---|
| ![Page of the device](doc/img/page-choose.png) | ![Small screen](doc/img/screen-096.png) ![Lovelace card](doc/img/card-timers.png) ![Top deck](doc/img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Related projects

The ReefTech projects fit together: the integrations bring your equipment into Home Assistant, the card displays and drives it, and the backup keeps it running through an outage. Each one also works on its own.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Project</th>
    <th>What it does</th>
    <th>Works with</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Red Sea ReefBeat devices, controlled locally with no cloud: ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun and ReefWave.<br />alert blueprint for abnormal modes, calibrations and low battery. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Aqua Medic pumps through the Gizwits cloud API: EcoDrift and SmartDrift wavemakers, DC Runner return and skimmer pumps, Reefdoser EVO 1, EVO 3 and EVO 5 dosing pumps.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>VSON automatic fish feeders through the VSON cloud API: the WP8621 feeder (feed now, battery, low-food alert), plus generic detection of any other VSON device. The WP8621 can also run fully local on ESPHome.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Cleaning and wear tracking for the equipment Home Assistant cannot talk to: flow pumps, return pumps, skimmers, media reactors, anything you service by hand.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Interactive graphical view of each device on your dashboard, and the only way to edit advanced schedules. Reads the three integrations above through the shared <code>reef_role</code> contract, with no card-side configuration. Also draws the power flows of reefbeatEnergyBackup. Its aquarium card brings your tank to life with ha-reeftank-component.</td>
    <td>all four integrations, and ha-reeftank-component for the aquarium</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>A living picture of your tank on the dashboard: your photo, lit by your real lamps, with animated fish and corals, and your devices and entities on it. Stores the aquariums and their livestock, records the feedings.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Fish, corals and textures of the aquarium card, downloaded and kept up to date by ha-reeftank-component.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(this repository)</i></td>
    <td>🚧 <b>In development.</b> A 3D-printed chamber and an ESP32-S3 camera that read colorimetric water tests (nitrate, nitrite, iodine...) in place of the eye, on its own or from Home Assistant. Values recorded in ha-reeftank-component, with their trend and the dose a ReefDose, Reefdoser EVO or Chihiros pump in assisted dosing proposes from them, applied after your yes.</td>
    <td>ha-reeftank-component, and ha-reefbeat-component or ha-aquamedic-component for assisted dosing (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>In development.</b> A 3D-printed recirculating CO₂ scrubber (soda lime): the air of the skimmer cup goes back through the soda lime instead of being released in the room. With its water trap and its monitoring in Home Assistant: soda lime usage seen by a camera, air flow and trap level, its own Lovelace card and a blueprint for the three alerts.</td>
    <td>on its own: its Lovelace card and its blueprint come with it</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Automation blueprints shared by the whole ecosystem: overdue maintenance found through the <code>reef_role</code> contract, devices that went unreachable, a periodic heater test and a relay watch. Eight languages.</td>
    <td>all four integrations</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Battery backup for power outages. A 24V LiFePO₄ pack driven by a Raspberry Pi, with pump speed degraded progressively according to the state of charge.</td>
    <td>standalone, or alongside ha-reefbeat-component and ha-reef-card</td>
  </tr>
</table>

All of them are documented together on the [ReefTech project page](https://elwinmage.github.io/reeftank/).

<!-- ecosystem:end -->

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
dist/          the Home Assistant card (notes in lovelace/)
pcb/           main board (camera board, screen, knob, charger, 5 V, power switch, light, buzzer): KiCad project, Gerber files, parts list (pcb/README.md)
homeassistant/ blueprint: say which vial is ready
doc/           the guide in eight languages (doc/<language>/), its pictures and the video (doc/img)
test/          host tests (simulated chamber) and browser tests of the page and of the card
tools/         pretend device for development, catalog snapshot, pictures of the documentation,
               spoken sentences (make_voice.py), the video (video/)
```

The tests it can read come from
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (water tests
that carry a colour chart); a snapshot is built in, the device refreshes it
once a day when it has a network.

## Licence

MIT, see [LICENSE](LICENSE). The DejaVu fonts in `cad/fonts` and
`esphome/fonts` have their own licence (`DejaVu-LICENSE.txt`).
