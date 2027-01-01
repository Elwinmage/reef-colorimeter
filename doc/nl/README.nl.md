# Rif-colorimeter 🧪
> Onderdeel van het [**ReefTech Project Ecosystem**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/nl/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> ReefTech is het aquariumdeel van [**ElwinTech**](https://elwinmage.github.io/elwintech/nl/) — het hele huis in Home Assistant, met zijn geanimeerde 3D-weergave.
<p align="center">
  <img src="../../icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Beschikbare talen: [<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/README.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/fr/README.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/de/README.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/es/README.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/it/README.it.md) <img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pl/README.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pt/README.pt.md)

Leest de colorimetrische watertests van een zeewateraquarium (nitraat, nitriet,
jodium…) in plaats van het oog: een 3D-geprinte kamer, een ESP32-S3-bord met
camera, een ESPHome-firmware en een Home Assistant-kaart.

## 🎬 Video

![Bouwen en gebruiken van de colorimeter, 2 minuten](../img/video-en.webp)

Twee minuten: de kamer onderdeel voor onderdeel in elkaar gezet, de
kalibratieplaten, drie buisjes na elkaar gelezen, daarna gaan de resultaten
via wifi naar Home Assistant en nemen twee doseerpompen de voorgestelde dosis
over. Engelse ondertitels, ook [in het Frans](../img/video-fr.webp).

## Functies

![De kamer in doorsnede](../img/sections_default.png)

- Het buisje staat in een gesloten kamer, altijd onder hetzelfde licht. De
  kleurenkaart van elke test wordt één keer gefotografeerd; grijze vlakjes die
  op elke foto te zien zijn, corrigeren het verlopen van het licht.
- **Reactietimers**, meerdere tegelijk: het eerste buisje dat klaar is, wordt
  als eerste gelezen; het apparaat piept (of spreekt) en selecteert het.
- **Herkent de test** aan de kleur van het buisje; als twee tests dezelfde tint
  hebben (nitriet en nitraat), onderscheiden de timers ze, of vraagt het
  apparaat het.
- Drie beveiligingen: een lege kamer geeft „geen buisje" in plaats van een
  waarde, een optionele tweede lezing herkent een reactie die nog niet klaar
  is, en een schakelaar aan de lade weigert een meting met open lade (en start
  die wanneer de lade sluit op een buisje dat klaar is).
- Met een **geheugenkaart** worden de foto's van elke kalibratie en de laatste
  metingen van elke test bewaard, met hun foto.
- Werkt **zelfstandig** (scherm en knoppen), **draagbaar** (eigen wifi en eigen
  pagina, zonder Home Assistant) en met **Home Assistant** (entiteiten, acties,
  kaart): dezelfde firmware, allemaal tegelijk. De waarden worden vastgelegd
  in de integratie [reeftank](https://github.com/Elwinmage/ha-reeftank-component);
  zolang Home Assistant weg is, wachten ze in het apparaat.
- **Trend en dosis.** Een vastgelegde waarde komt terug met hoe ze veranderde
  sinds de vorige en met de dosis die elke doseerpomp in geassisteerd doseren
  ervan voorstelt ([redsea](https://github.com/Elwinmage/ha-reefbeat-component)
  ReefDose, [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component)
  Reefdoser EVO, reeftank Chihiros): „jodium 50 ppb, 10 lager; dosis 2,1 → 2,5 mL per dag". Ja
  stelt ze in op de pomp, nee laat ze openstaan: op het scherm, de pagina en de
  kaart.

> **Status: 0.4.0, nog niet op echte hardware geprobeerd.** De firmware
> compileert voor beide borden en de logica wordt getest op een computer met
> een gesimuleerde kamer; er is nog geen onderdeel geprint. Zie de beperkingen
> in de handleiding.

## De hoofdprint

![De hoofdprint](../img/main-board-3d.webp)

[**Onderdelenlijst**](parts.nl.md): alles wat u voor deze print moet kopen, per soort, met de merktekens die erop staan.

[**3D-weergave om te draaien**](../3d/main-board.html): download deze pagina en open ze in een browser; ze werkt zonder netwerk (van boven en van onder, uit elkaar, in de behuizing).

Alles op één print: het camerabord wordt er van onderen ingestoken; scherm, draaiknop, lader en omvormer staan erop. De Gerber-bestanden, de onderdelenlijst en de te printen delen staan in [`pcb/`](../../pcb/README.md) en `cad/exports/power-board/`. Er is nog geen print gemaakt.

| | |
|---|---|
| ![case](../img/power-board-case.png) | ![below](../img/power-board-3d-below.png) |

## Handleiding

**[De handleiding](guide.nl.md)**: de minimale opbouw (de kamer, een
camerabord en een verlichting), daarna elke optie apart: ladeschakelaar,
scherm, knoppen, accu, geluid, status-LED, geheugenkaart; de firmware, de
eerste instelling, het dagelijks gebruik en Home Assistant.

| | |
|---|---|
| ![Pagina van het apparaat](../img/page-choose.png) | ![Klein scherm](../img/screen-096.png) ![Lovelace-kaart](../img/card-timers.png) ![Bovendek](../img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Verwante projecten

De ReefTech-projecten grijpen in elkaar: de integraties brengen uw apparatuur in Home Assistant, de kaart toont en bedient ze, en de back-up houdt alles draaiend tijdens een stroomuitval. Elk werkt ook op zichzelf.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Project</th>
    <th>Rol</th>
    <th>Werkt samen met</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Red Sea ReefBeat-apparaten, lokaal aangestuurd zonder cloud: ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun en ReefWave.<br />blueprint met meldingen voor afwijkende modi, kalibraties en lage accu. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Aqua Medic-pompen via de Gizwits-cloud-API: EcoDrift- en SmartDrift-stromingspompen, DC Runner opvoer- en afschuimerpompen, Reefdoser EVO 1, EVO 3 en EVO 5 doseerpompen.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>VSON automatische voederautomaten via de VSON-cloud-API: de WP8621-voederautomaat (voeren, accu, waarschuwing bij weinig voer) en generieke detectie van elk ander VSON-apparaat. De WP8621 kan ook volledig lokaal draaien op ESPHome.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Schoonmaak- en slijtageopvolging voor apparatuur die Home Assistant niet kan uitlezen: stromingspompen, opvoerpompen, eiwitafschuimers, reactoren, alles wat u met de hand onderhoudt.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Interactieve grafische weergave van elk apparaat op uw dashboard, en de enige manier om geavanceerde schema's te bewerken. Leest de drie integraties via het gedeelde <code>reef_role</code>-contract, zonder configuratie aan de kaartzijde. Tekent ook de energiestromen van reefbeatEnergyBackup. De aquariumkaart brengt uw bak tot leven met ha-reeftank-component.</td>
    <td>alle vier de integraties, en ha-reeftank-component voor het aquarium</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>Een levend beeld van uw bak op het dashboard: uw foto, verlicht door uw echte lampen, met geanimeerde vissen en koralen, en uw apparaten en entiteiten erop. Bewaart de aquaria en hun bezetting, legt de voederingen vast.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Vissen, koralen en texturen van de aquariumkaart, gedownload en bijgehouden door ha-reeftank-component.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(deze repository)</i></td>
    <td>🚧 <b>In ontwikkeling.</b> Een 3D-geprinte kamer en een ESP32-S3-camera die colorimetrische watertests (nitraat, nitriet, jodium…) lezen in plaats van het oog, zelfstandig of vanuit Home Assistant. Waarden vastgelegd in ha-reeftank-component, met hun trend en de dosis die een ReefDose, Reefdoser EVO of Chihiros-pomp in geassisteerd doseren ervan voorstelt, toegepast na uw ja.</td>
    <td>ha-reeftank-component, en ha-reefbeat-component of ha-aquamedic-component voor geassisteerd doseren (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>In ontwikkeling.</b> Een 3D-geprinte CO₂-scrubber met recirculatie (natronkalk): de lucht uit de beker van de afschuimer gaat weer door de natronkalk in plaats van de kamer in. Met een waterafscheider en opvolging in Home Assistant: verbruik van de natronkalk gezien door een camera, luchtstroom en niveau van de afscheider, een eigen Lovelace-kaart en een blueprint voor de drie meldingen.</td>
    <td>zelfstandig: de Lovelace-kaart en de blueprint zitten erbij</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Automatiserings-blueprints voor het hele ecosysteem: achterstallig onderhoud gevonden via het <code>reef_role</code>-contract, apparaten die onbereikbaar zijn geworden, een periodieke verwarmertest en relaisbewaking. Acht talen.</td>
    <td>alle vier de integraties</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Accuback-up bij stroomuitval. Een 24V LiFePO₄-pakket aangestuurd door een Raspberry Pi, met de pompsnelheid die geleidelijk zakt met de laadtoestand.</td>
    <td>zelfstandig, of samen met ha-reefbeat-component en ha-reef-card</td>
  </tr>
</table>

Alles staat samen gedocumenteerd op de [ReefTech-projectpagina](https://elwinmage.github.io/reeftank/).

<!-- ecosystem:end -->

## Inhoud van de repository

```
cad/           de geprinte onderdelen: FreeCAD-model, generator, controle, STL/STEP   (cad/README.md)
esphome/       de firmware
  components/reef_colorimeter/   de ESPHome-component (C++), zijn pagina (index.html)
  packages/    één YAML per bord en per optie: scherm, knoppen, zoemer, luidspreker, stem, LED,
               accu, geheugenkaart, ladeschakelaar, MQTT, licht via MOSFET of relais
  voice/       de gesproken zinnen van de stempakketten
  builds/      de kant-en-klare images van de releases
  reef-colorimeter.yaml          configuratie om te kopiëren en aan te passen
dist/          de Home Assistant-kaart
pcb/           hoofdprint (camerabord, scherm, draaiknop, lader, 5 V, uitschakeling, licht, zoemer): KiCad-project, Gerber-bestanden, onderdelenlijst (pcb/README.md)
homeassistant/ blueprint: melden welk buisje klaar is
doc/           de handleiding in acht talen (doc/<taal>/), de afbeeldingen en de video (doc/img)
test/          tests op de computer (gesimuleerde kamer) en browsertests van de pagina en de kaart
tools/         gesimuleerd apparaat voor de ontwikkeling, kopie van de catalogus, afbeeldingen van de documentatie,
               gesproken zinnen (make_voice.py), de video (video/)
```

De tests die het kan lezen, komen uit
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (watertests
met een kleurenkaart); er is een kopie ingebouwd, het apparaat werkt die eens
per dag bij als het netwerk heeft.

## Licentie

MIT, zie [LICENSE](../../LICENSE). De DejaVu-lettertypen in `cad/fonts` en
`esphome/fonts` hebben hun eigen licentie (`DejaVu-LICENSE.txt`).
