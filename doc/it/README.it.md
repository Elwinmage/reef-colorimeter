# Colorimetro da reef 🧪
> Parte dell'[**ecosistema ReefTech**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/it/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> ReefTech è il polo acquario di [**ElwinTech**](https://elwinmage.github.io/elwintech/it/) — tutta la casa in Home Assistant, con la sua vista 3D animata.
<p align="center">
  <img src="../../icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Lingue disponibili: [<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/README.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/fr/README.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/de/README.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/es/README.es.md) <img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/nl/README.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pl/README.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pt/README.pt.md)

Legge al posto dell'occhio i test colorimetrici dell'acqua di un acquario
marino (nitrato, nitrito, iodio…): una camera stampata in 3D, una scheda
ESP32-S3 con fotocamera, un firmware ESPHome e una card di Home Assistant.

## 🎬 Video

![Montaggio e uso del colorimetro, 2 minuti](../img/video-en.webp)

Due minuti: la camera montata pezzo per pezzo, le piastre di calibrazione, tre
provette lette una dopo l'altra, poi i risultati che vanno via Wi-Fi a Home
Assistant e due pompe dosatrici che applicano la dose proposta. Sottotitoli in
inglese, anche [in francese](../img/video-fr.webp).

## Funzionalità

![La camera in sezione](../img/sections_default.png)

- La provetta sta in una camera chiusa, sempre sotto la stessa luce. La scala
  dei colori di ogni kit si fotografa una volta sola; delle pastiglie grigie
  visibili in ogni foto correggono la deriva della luce.
- **Timer di reazione**, più d'uno alla volta: la prima provetta pronta è la
  prima a essere letta, l'apparecchio suona (o parla) e la seleziona.
- **Riconosce il test** dal colore della provetta; quando due test hanno la
  stessa tinta (nitrito e nitrato), i timer li distinguono, oppure
  l'apparecchio lo chiede.
- Tre protezioni: una camera vuota dà «nessuna provetta» invece di un valore,
  una seconda lettura facoltativa riconosce una reazione non finita, e un
  interruttore sul cassetto rifiuta una misura a cassetto aperto (e la avvia
  quando il cassetto si chiude su una provetta pronta).
- Con una **scheda di memoria** si conservano le foto di ogni calibrazione e le
  ultime misure di ogni test, con la loro foto.
- Funziona **da solo** (schermo e pulsanti), **portatile** (il suo Wi-Fi e la
  sua pagina, senza Home Assistant) e con **Home Assistant** (entità, azioni,
  card): lo stesso firmware, tutto insieme. I valori vengono registrati
  nell'integrazione [reeftank](https://github.com/Elwinmage/ha-reeftank-component);
  aspettano nell'apparecchio finché Home Assistant non c'è.
- **Tendenza e dose.** Un valore registrato torna con la sua variazione dal
  precedente e con la dose che ogni pompa dosatrice in dosaggio assistito ne
  ricava ([redsea](https://github.com/Elwinmage/ha-reefbeat-component)
  ReefDose, [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component)
  Reefdoser EVO, reeftank Chihiros): «iodio 50 ppb, 10 in meno; dose 2,1 → 2,5 mL al giorno». Sì la
  imposta sulla pompa, no la lascia in sospeso: sullo schermo, sulla pagina e
  sulla card.

> **Stato: 0.4.0, non ancora provato su hardware reale.** Il firmware compila
> per le due schede e la sua logica è provata su computer con una camera
> simulata; nessun pezzo è ancora stato stampato. Vedere i limiti nella guida.

## La scheda principale

![La scheda principale](../img/main-board-3d.webp)

[**Elenco dei componenti**](parts.it.md): tutto ciò che serve acquistare per questa scheda, per famiglie, con le sigle stampate.

[**Vista 3D da ruotare**](../3d/main-board.html): scaricare questa pagina e aprirla in un browser; funziona senza rete (viste da sopra e da sotto, esplosa, nella scatola).

Tutto su un'unica scheda: la scheda della fotocamera si innesta da sotto; schermo, manopola, caricatore ed elevatore stanno sopra. I file Gerber, l'elenco dei componenti e i pezzi da stampare sono in [`pcb/`](../../pcb/README.md) e `cad/exports/power-board/`. Nessuna scheda è ancora stata prodotta.

| | |
|---|---|
| ![case](../img/power-board-case.png) | ![below](../img/power-board-3d-below.png) |

## Guida

**[La guida](guide.it.md)**: il montaggio minimo (la camera, una scheda con
fotocamera e un'illuminazione), poi ogni opzione a sé: interruttore del
cassetto, schermo, pulsanti, batteria, suono, LED di stato, scheda di memoria;
il firmware, la prima configurazione, l'uso quotidiano e Home Assistant.

| | |
|---|---|
| ![Pagina dell'apparecchio](../img/page-choose.png) | ![Schermo piccolo](../img/screen-096.png) ![Card Lovelace](../img/card-timers.png) ![Ripiano superiore](../img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Progetti correlati

I progetti ReefTech si incastrano tra loro: le integrazioni portano la tua attrezzatura in Home Assistant, la scheda la mostra e la pilota, e il backup la mantiene in funzione durante un blackout. Ognuno funziona anche da solo.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Progetto</th>
    <th>Ruolo</th>
    <th>Funziona con</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Dispositivi Red Sea ReefBeat, pilotati in locale senza cloud: ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun e ReefWave.<br />blueprint di allerta per modalità anomale, calibrazioni e batteria scarica. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Pompe Aqua Medic tramite l'API cloud Gizwits: pompe di movimento EcoDrift e SmartDrift, pompe DC Runner di risalita e dello schiumatoio, pompe dosometriche Reefdoser EVO 1, EVO 3 ed EVO 5.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>Alimentatori automatici VSON tramite l'API cloud VSON: l'alimentatore WP8621 (alimenta, batteria, avviso cibo scarso) e rilevamento generico di qualsiasi altro dispositivo VSON. Il WP8621 può anche funzionare totalmente in locale con ESPHome.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Tracciamento di pulizia e usura per l'attrezzatura che Home Assistant non può interrogare: pompe di movimento, pompe di risalita, schiumatoi, reattori, tutto ciò che curi a mano.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Vista grafica interattiva di ogni dispositivo sulla tua dashboard, e unico modo per modificare le programmazioni avanzate. Legge le quattro integrazioni tramite il contratto <code>reef_role</code> comune, senza configurazione lato scheda. Disegna anche i flussi di energia di reefbeatEnergyBackup. La sua scheda acquario dà vita alla vostra vasca con ha-reeftank-component.</td>
    <td>tutte e quattro le integrazioni, e ha-reeftank-component per l'acquario</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>Un'immagine viva della vostra vasca sulla plancia: la vostra foto, illuminata dalle vostre vere lampade, con pesci e coralli animati, e sopra i vostri dispositivi ed entità. Conserva gli acquari e la loro fauna, registra le alimentazioni.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Pesci, coralli e texture della scheda acquario, scaricati e tenuti aggiornati da ha-reeftank-component.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(questo repository)</i></td>
    <td>🚧 <b>In fase di sviluppo.</b> Una camera stampata in 3D e una fotocamera ESP32-S3 che leggono al posto dell'occhio i test colorimetrici dell'acqua (nitrato, nitrito, iodio…), da sole o da Home Assistant. Valori registrati in ha-reeftank-component, con la loro tendenza e la dose che una ReefDose, una Reefdoser EVO o una pompa Chihiros in dosaggio assistito ne ricava, applicata dopo il vostro sì.</td>
    <td>ha-reeftank-component, e ha-reefbeat-component o ha-aquamedic-component per il dosaggio assistito (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>In fase di sviluppo.</b> Uno scrubber di CO₂ a ricircolo (calce sodata) stampato in 3D: l'aria del bicchiere dello schiumatoio ripassa nella calce sodata invece di uscire nella stanza. Con la sua trappola per l'acqua e il monitoraggio in Home Assistant: consumo della calce sodata visto da una fotocamera, flusso d'aria e livello della trappola, la sua scheda Lovelace e un blueprint per i tre avvisi.</td>
    <td>da solo: scheda Lovelace e blueprint sono inclusi</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Blueprint di automazione comuni a tutto l'ecosistema: manutenzioni scadute trovate tramite il contratto <code>reef_role</code>, dispositivi diventati irraggiungibili, un test periodico dei riscaldatori e una sorveglianza dei relè. Otto lingue.</td>
    <td>tutte e quattro le integrazioni</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Backup a batteria in caso di blackout. Un pacco 24V LiFePO₄ gestito da un Raspberry Pi, con degrado progressivo della velocità delle pompe in base allo stato di carica.</td>
    <td>da solo, o insieme a ha-reefbeat-component e ha-reef-card</td>
  </tr>
</table>

Sono tutti documentati insieme sulla [pagina del progetto ReefTech](https://elwinmage.github.io/reeftank/).

<!-- ecosystem:end -->

## Contenuto del repository

```
cad/           i pezzi stampati: modello FreeCAD, generatore, validazione, STL/STEP   (cad/README.md)
esphome/       il firmware
  components/reef_colorimeter/   il componente ESPHome (C++), la sua pagina (index.html)
  packages/    un YAML per scheda e per opzione: schermo, pulsanti, cicalino, altoparlante, voce, LED,
               batteria, scheda di memoria, interruttore del cassetto, MQTT, luce tramite MOSFET o relè
  voice/       le frasi parlate dei pacchetti voce
  builds/      le immagini pronte delle versioni
  reef-colorimeter.yaml          configurazione da copiare e adattare
dist/          la card di Home Assistant
pcb/           scheda principale (scheda della fotocamera, schermo, manopola, caricatore, 5 V, interruzione, luce, cicalino): progetto KiCad, file Gerber, elenco dei componenti (pcb/README.md)
homeassistant/ blueprint: annunciare quale provetta è pronta
doc/           la guida in otto lingue (doc/<lingua>/), le sue immagini e il video (doc/img)
test/          test su computer (camera simulata) e test nel browser della pagina e della card
tools/         apparecchio simulato per lo sviluppo, copia del catalogo, immagini della documentazione,
               frasi parlate (make_voice.py), il video (video/)
```

I test che sa leggere vengono da
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (test
dell'acqua con scala dei colori); una copia è integrata, e l'apparecchio la
aggiorna una volta al giorno quando ha la rete.

## Licenza

MIT, vedere [LICENSE](../../LICENSE). I caratteri DejaVu di `cad/fonts` e
`esphome/fonts` hanno una propria licenza (`DejaVu-LICENSE.txt`).
