# Reef-Kolorimeter 🧪
> Teil des [**ReefTech Project Ecosystem**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/de/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> ReefTech ist der Aquarium-Bereich von [**ElwinTech**](https://elwinmage.github.io/elwintech/de/) — das ganze Haus in Home Assistant, mit seiner animierten 3D-Ansicht.
<p align="center">
  <img src="../../icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Verfügbare Sprachen: [<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/README.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/fr/README.fr.md) <img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/es/README.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/it/README.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/nl/README.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pl/README.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pt/README.pt.md)

Liest die kolorimetrischen Wassertests eines Meerwasseraquariums (Nitrat,
Nitrit, Iod…) anstelle des Auges: eine 3D-gedruckte Kammer, ein ESP32-S3-Board
mit Kamera, eine ESPHome-Firmware und eine Home-Assistant-Karte.

## 🎬 Video

![Aufbau und Verwendung des Kolorimeters, 2 Minuten](../img/video-en.webp)

Zwei Minuten: die Kammer Teil für Teil zusammengebaut, die Kalibrierplatten,
drei Küvetten nacheinander gelesen, dann gehen die Ergebnisse per WLAN an
Home Assistant und zwei Dosierpumpen übernehmen die vorgeschlagene Dosis.
Untertitel auf Englisch, auch [auf Französisch](../img/video-fr.webp).

## Funktionen

![Die Kammer im Schnitt](../img/sections_default.png)

- Die Küvette steht in einer geschlossenen Kammer, immer unter demselben Licht.
  Die Farbskala jedes Tests wird einmal fotografiert; graue Felder, die auf
  jedem Bild zu sehen sind, gleichen das Driften des Lichts aus.
- **Reaktions-Timer**, mehrere gleichzeitig: die zuerst fertige Küvette wird
  zuerst gelesen, das Gerät piept (oder spricht) und wählt sie aus.
- **Erkennt den Test** an der Farbe der Küvette; haben zwei Tests denselben
  Farbton (Nitrit und Nitrat), unterscheiden die Timer sie, oder das Gerät
  fragt nach.
- Drei Sicherungen: eine leere Kammer ergibt „keine Küvette" statt eines Werts,
  eine optionale zweite Lesung erkennt eine noch nicht abgeschlossene Reaktion,
  und ein Schalter an der Schublade verweigert eine Messung bei offener
  Schublade (und startet sie, wenn sich die Schublade über einer fertigen
  Küvette schließt).
- Mit einer **Speicherkarte** werden die Fotos jeder Kalibrierung und die
  letzten Messungen jedes Tests aufbewahrt, mit ihrem Foto.
- Funktioniert **allein** (Display und Tasten), **mobil** (eigenes WLAN und
  eigene Seite, ohne Home Assistant) und mit **Home Assistant** (Entitäten,
  Aktionen, Karte): dieselbe Firmware, alles gleichzeitig. Die Werte werden in
  der Integration [reeftank](https://github.com/Elwinmage/ha-reeftank-component)
  gespeichert; ist Home Assistant nicht erreichbar, warten sie im Gerät.
- **Tendenz und Dosis.** Ein gespeicherter Wert kommt zurück mit seiner
  Veränderung seit dem vorigen und mit der Dosis, die jede Dosierpumpe in der
  assistierten Dosierung daraus vorschlägt
  ([redsea](https://github.com/Elwinmage/ha-reefbeat-component) ReefDose,
  [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component) Reefdoser
  EVO, reeftank Chihiros): „Iod 50 ppb, 10 weniger; Dosis 2,1 → 2,5 mL pro Tag". Ja stellt sie an
  der Pumpe ein, Nein lässt sie ausstehen: am Display, auf der Seite und auf
  der Karte.

> **Stand: 0.4.0, noch nicht an echter Hardware ausprobiert.** Die Firmware
> kompiliert für beide Boards und ihre Logik wird auf einem Computer mit einer
> simulierten Kammer getestet; noch kein Teil wurde gedruckt. Siehe die
> Grenzen in der Anleitung.

## Die Hauptplatine

![Die Hauptplatine](../img/main-board-3d.webp)

[**Stückliste**](parts.de.md): alles, was für diese Platine zu kaufen ist, nach Gruppen, mit den aufgedruckten Kennungen.

[**3D-Ansicht zum Drehen**](../3d/main-board.html): diese Seite herunterladen und im Browser öffnen; sie funktioniert ohne Netz (Ansicht von oben und unten, zerlegt, im Gehäuse).

Alles auf einer Platine: Das Kamera-Board wird von unten eingesteckt, Display, Drehknopf, Lader und Wandler sitzen darauf. Gerber-Dateien, Stückliste und Druckteile liegen in [`pcb/`](../../pcb/README.md) und `cad/exports/power-board/`. Es wurde noch keine Platine hergestellt.

| | |
|---|---|
| ![case](../img/power-board-case.png) | ![below](../img/power-board-3d-below.png) |

## Anleitung

**[Die Anleitung](guide.de.md)**: der Minimalaufbau (die Kammer, ein
Kamera-Board und eine Beleuchtung), dann jede Option für sich:
Schubladenschalter, Display, Tasten, Akku, Ton, Status-LED, Speicherkarte;
die Firmware, die Ersteinrichtung, der tägliche Gebrauch und Home Assistant.

| | |
|---|---|
| ![Seite des Geräts](../img/page-choose.png) | ![Kleines Display](../img/screen-096.png) ![Lovelace-Karte](../img/card-timers.png) ![Oberes Deck](../img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Verwandte Projekte

Die ReefTech-Projekte greifen ineinander: die Integrationen bringen Ihre Geräte in Home Assistant, die Karte zeigt und steuert sie, und das Backup hält sie bei einem Stromausfall am Laufen. Jedes funktioniert auch für sich allein.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Projekt</th>
    <th>Funktion</th>
    <th>Arbeitet mit</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Red Sea ReefBeat-Geräte, lokal gesteuert ohne Cloud: ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun und ReefWave.<br />Alarm-Blueprint für abweichende Modi, Kalibrierungen und niedrigen Akkustand. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Aqua Medic-Pumpen über die Gizwits-Cloud-API: EcoDrift- und SmartDrift-Strömungspumpen, DC Runner Rückförder- und Abschäumerpumpen, Reefdoser EVO 1, EVO 3 und EVO 5 Dosierpumpen.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>VSON-Futterautomaten über die VSON-Cloud-API: der WP8621 (Füttern, Akku, Warnung bei wenig Futter) und generische Erkennung jedes anderen VSON-Geräts. Der WP8621 kann auch vollständig lokal mit ESPHome laufen.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Reinigungs- und Verschleißverfolgung für Geräte, die Home Assistant nicht erreicht: Strömungspumpen, Rückförderpumpen, Abschäumer, Reaktoren, alles was von Hand gewartet wird.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Interaktive grafische Ansicht jedes Geräts auf Ihrem Dashboard und der einzige Weg, erweiterte Zeitpläne zu bearbeiten. Liest die vier Integrationen über den gemeinsamen <code>reef_role</code>-Vertrag, ohne Konfiguration auf Kartenseite. Zeichnet außerdem die Energieflüsse von reefbeatEnergyBackup. Ihre Aquariumkarte erweckt Ihr Becken mit ha-reeftank-component zum Leben.</td>
    <td>alle vier Integrationen und ha-reeftank-component für das Aquarium</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>Ein lebendiges Bild Ihres Beckens auf dem Dashboard: Ihr Foto, beleuchtet von Ihren echten Lampen, mit animierten Fischen und Korallen und Ihren Geräten und Entitäten darauf. Speichert die Aquarien und ihren Besatz, protokolliert die Fütterungen.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Fische, Korallen und Texturen der Aquariumkarte, von ha-reeftank-component heruntergeladen und aktuell gehalten.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(dieses Repository)</i></td>
    <td>🚧 <b>In Entwicklung.</b> Eine 3D-gedruckte Kammer und eine ESP32-S3-Kamera, die kolorimetrische Wassertests (Nitrat, Nitrit, Iod…) anstelle des Auges lesen, allein oder aus Home Assistant. Die Werte werden in ha-reeftank-component gespeichert, mit ihrer Tendenz und der Dosis, die eine ReefDose, ein Reefdoser EVO oder eine Chihiros-Pumpe in assistierter Dosierung daraus vorschlägt, angewendet nach Ihrem Ja.</td>
    <td>ha-reeftank-component, und ha-reefbeat-component oder ha-aquamedic-component für die assistierte Dosierung (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>In Entwicklung.</b> Ein 3D-gedruckter CO₂-Abscheider im Umluftbetrieb (Atemkalk): Die Luft aus dem Abschäumertopf läuft wieder durch den Atemkalk, statt in den Raum zu entweichen. Mit Wasserabscheider und Überwachung in Home Assistant: Verbrauch des Atemkalks per Kamera, Luftstrom und Füllstand des Abscheiders, eigene Lovelace-Karte und ein Blueprint für die drei Warnungen.</td>
    <td>eigenständig: Lovelace-Karte und Blueprint sind dabei</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Automatisierungs-Blueprints für das gesamte Ökosystem: überfällige Wartungen, über den <code>reef_role</code>-Vertrag gefunden, nicht mehr erreichbare Geräte, ein regelmäßiger Heizertest und eine Relaisüberwachung. Acht Sprachen.</td>
    <td>alle vier Integrationen</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Batterie-Backup bei Stromausfall. Ein 24V LiFePO₄-Pack, gesteuert von einem Raspberry Pi, mit schrittweiser Reduzierung der Pumpendrehzahl je nach Ladezustand.</td>
    <td>eigenständig oder zusammen mit ha-reefbeat-component und ha-reef-card</td>
  </tr>
</table>

Alle zusammen sind auf der [ReefTech-Projektseite](https://elwinmage.github.io/reeftank/) dokumentiert.

<!-- ecosystem:end -->

## Inhalt des Repositorys

```
cad/           die Druckteile: FreeCAD-Modell, Generator, Prüfung, STL/STEP   (cad/README.md)
esphome/       die Firmware
  components/reef_colorimeter/   die ESPHome-Komponente (C++), ihre Seite (index.html)
  packages/    ein YAML pro Board und pro Option: Display, Tasten, Summer, Lautsprecher, Sprache, LED,
               Akku, Speicherkarte, Schubladenschalter, MQTT, Licht über MOSFET oder Relais
  voice/       die gesprochenen Sätze der Sprachpakete
  builds/      die fertigen Images der Releases
  reef-colorimeter.yaml          Konfiguration zum Kopieren und Anpassen
dist/          die Home-Assistant-Karte
pcb/           Hauptplatine (Kamera-Board, Display, Drehknopf, Lader, 5 V, Abschaltung, Licht, Summer): KiCad-Projekt, Gerber-Dateien, Stückliste (pcb/README.md)
homeassistant/ Blueprint: ansagen, welche Küvette fertig ist
doc/           die Anleitung in acht Sprachen (doc/<Sprache>/), ihre Bilder und das Video (doc/img)
test/          Tests am Computer (simulierte Kammer) und Browser-Tests der Seite und der Karte
tools/         simuliertes Gerät für die Entwicklung, Katalog-Kopie, Bilder der Dokumentation,
               gesprochene Sätze (make_voice.py), das Video (video/)
```

Die lesbaren Tests stammen aus
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog)
(Wassertests mit Farbskala); eine Kopie ist eingebaut, das Gerät aktualisiert
sie einmal am Tag, wenn es Netz hat.

## Lizenz

MIT, siehe [LICENSE](../../LICENSE). Die DejaVu-Schriften in `cad/fonts` und
`esphome/fonts` haben ihre eigene Lizenz (`DejaVu-LICENSE.txt`).
