[← Terug naar de hoofdpagina](README.nl.md)

[<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/>](../en/guide.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/>](../fr/guide.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/>](../de/guide.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/>](../es/guide.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/>](../it/guide.it.md) <img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/>](../pl/guide.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>](../pt/guide.pt.md)

# Rif-colorimeter: bouwen, instellen en gebruiken

> Vertaald uit de [Engelse handleiding](../en/guide.md); bij verschillen geldt
> die.

De colorimeter leest colorimetrische watertests (nitraat, nitriet, jodium…)
in plaats van het oog: het buisje staat in een gesloten kamer, altijd onder
hetzelfde licht, een camera fotografeert het en vergelijkt de kleur met de
kleurenkaart van de test, die één keer gefotografeerd is.

> **Status.** De firmware compileert voor beide borden en de logica wordt
> getest op een computer met een gesimuleerde kamer, maar **er is nog niets op
> een echt bord gelopen**, en er is geen onderdeel geprint. Zie *Bekende
> beperkingen*.

![Bouwen en gebruiken van de colorimeter, 2 minuten](../img/video-en.webp)

**Video (2 min, Engelse ondertitels):** de kamer onderdeel voor onderdeel in
elkaar gezet, drie buisjes gelezen, daarna Home Assistant en geassisteerd
doseren. Ook [met Franse ondertitels](../img/video-fr.webp).

## 1. Drie manieren van gebruik

Dezelfde firmware doet alle drie, tegelijk:

| | Wat het vraagt | Hoe |
|---|---|---|
| **Zelfstandig** | een scherm en 1 tot 3 knoppen | test kiezen, timers starten en meten met de knoppen, de waarde op het scherm aflezen |
| **Draagbaar** | een telefoon | het apparaat opent zijn eigen wifi en toont zijn pagina: alles vanuit de browser, zonder Home Assistant, zonder netwerk |
| **Home Assistant** | de ESPHome-integratie | entiteiten, acties, Lovelace-kaart; waarden vastgelegd in reeftank |

In alle drie gevallen gaan de waarden naar Home Assistant zodra het bereikbaar
is; anders wachten ze in het apparaat (tot 50) en vertrekken ze met hun datum
wanneer het terug is. Zonder netwerk heeft het apparaat geen klok: de pagina
geeft het de tijd van de telefoon wanneer ze geopend wordt, en eerdere waarden
worden op hun leeftijd gedateerd zolang het apparaat niet herstart.

## 2. De minimale opbouw

Wat er nodig is om te meten, en niets meer: de geprinte kamer, een camerabord
en een verlichting. Zonder scherm of knoppen gebeurt alles vanaf de pagina van
het apparaat (telefoon of computer) of vanuit Home Assistant. Al het andere is
een optie, toe te voegen wanneer u wilt (§3). De referenties van alle
onderdelen staan samen in §3.10.

| | Wat het vraagt |
|---|---|
| Bord | een **Freenove ESP32-S3-WROOM CAM** of een **Seeed XIAO ESP32S3 Sense**, gevoed via de USB-kabel |
| Licht | 20 cm **witte 5 V COB-ledstrip**, CRI 90 of meer, 4000 tot 5000 K, 8 mm breed, in vier stukken van 5 cm te knippen; een logic-level MOSFET om hem te schakelen (IRLZ44N, of een dubbele AOD4184-module); twee weerstanden, 220 Ω en 10 kΩ |
| Geprinte onderdelen | de kap `01`, de lade `02`, de buisjesplaat `03`, de kalibratieplaat van elk testmerk (`04` Red Sea, `05` Colombo), de diffusor `06`, de hoed `07`, de bordhouder `08` en zijn klem `12` |
| Klein materiaal | twee vierkantjes van 20 mm mat grijs karton (de referenties van de buisjesplaat), lijm, twee zelftappende schroeven M3 x 8 (de klem), twee stukjes filament van 1,75 mm (de paspennen van de houder) |

**In elkaar zetten.** De kap staat op tafel, de diffusor erop, de hoed
bovenop, met het licht binnen in zijn frame gelijmd. Het bord gaat in zijn
houder, die op het deksel gelijmd is (zie onder). De lade schuift van voren
erin met een witte plaat. Printen, details en aan te passen maten:
[`cad/README.md`](../../cad/README.md).

**De bordhouder** (onderdelen `08` en `12`, voor het Freenove-bord).

![De bordhouder](../img/board-holder.png)

*Links de houder op het deksel; rechts het bord op zijn plaats. 1 haken van de
antenne, 2 uitsparing en zitting van de camera, 3 vlakken waarop de
afscherming en de USB-aansluitingen rusten, 4 voorste aanslagen, 5 achterste
aanslagen, 6 zuiltjes van de klem, 7 paspennen, 8 klem.*

![De bordhouder, in de lengte van het bord doorgesneden](../img/board-holder-section.png)

*Doorsnede in de lengte van het bord, antenne links. 1 haak, 2 camera op zijn
zitting, 3 lens in het gat van het deksel, 4 afscherming van de module op zijn
vlak, 5 USB-aansluiting op haar vlak, 6 lip van de klem op de achterkant van
het bord, 7 paspen. De grote groene rechthoek erachter is een rij pinnen.*

Het bord ligt **camera omlaag, pinnen omhoog**, USB-aansluitingen naar achteren.
De afscherming van zijn module en zijn twee USB-aansluitingen rusten op twee
vlakken van de houder; de soldeerpunten van de pinnen raken niets. De camera,
los aan het eind van haar flatcable, zakt in een uitsparing waarvan de bodem
haar zitting is: die uitsparing, niet het bord, zet de lens op de as.

1. **De houder lijmen.** Zijn omtrek is in het deksel gegraveerd, en twee
   blinde gaten van 2 mm passen daar bij die van de houder: steek er twee
   stukjes filament van 1,75 mm in, 6 mm lang, die houden de houder op zijn
   plaats terwijl de lijm hardt. De uitsparing van de camera komt boven het
   gat van het deksel.
2. **Het bord schuin houden**, het USB-uiteinde zo'n 30 graden omhoog, en het
   in de lengte schuiven tot de antenne onder de twee haken zit.
3. **Het bord neerklappen.** De camera gaat aan de kant van de
   USB-aansluitingen in haar uitsparing (de uitsparing is daarvoor aan die kant
   1,8 mm langer) en het bord valt tussen zijn vier aanslagen. Gaat de camera,
   hangend aan haar kabel, er niet vanzelf in, leid haar dan vanaf de zijkant
   van de houder, die open is. De geheugenkaart kan in haar sleuf blijven.
4. **De klem vastschroeven** op zijn twee zuiltjes, zijn lip op de achterkant
   van het bord, tussen de twee rijen pinnen: twee schroeven M3 x 8, met
   gevoel. De lip raakt het bord voordat de voetjes de zuiltjes raken: de
   schroeven houden het bord vast.

Het bord eruit halen: de twee schroeven, de klem, dan het USB-uiteinde
optillen; de draden kunnen aangesloten blijven. De USB-aansluitingen blijven
vrij onder de klem, en de uitsparing van het dek laat een kabel bij elk van
beide.

De knoppen BOOT en RST van het bord, en zijn leds, komen onderaan, buiten
bereik. Flash het bord voor het inbouwen, of via de aansluiting met het
opschrift `USB-UART` op de achterkant van het bord (leesbaar als het bord op
zijn plaats zit), die het vanzelf in flashmodus zou moeten zetten; latere
updates gaan via wifi.

> **Twee maten om te controleren voor het printen.** De hoogte van de
> vierkante voet van de camera (`cam_sq_h`, 2,5 mm, geschat van een foto): de
> zitting ligt 0,3 mm lager; met een hogere voet zou het bord op de camera
> rusten, met een lagere zou de camera speling hebben. En de hoogte van de
> afscherming en de USB-aansluitingen boven het bord (`comp_h`, 3,2 mm): leg
> het bord plat op een tafel, camera opzij; beide moeten hem tegelijk raken.

Los gelaten wordt de camera aan drie kanten door haar uitsparing gehouden en
van boven door de afscherming; naar de USB-aansluitingen toe houdt ze 1,8 mm.
Een stukje dunne dubbelzijdige tape tussen haar en de afscherming neemt die
speling weg: plak het bij de eerste montage, met de camera in haar uitsparing,
zodat het op de juiste plek vastzit.

Voor de XIAO is er nog geen houder.

**Licht.** Vier stukken strip van 5 cm, op de markeringen geknipt, één in het
midden van elke binnenwand van het frame van de hoed, parallel verbonden: de
`+` samen, de `-` samen. Het hele frame rond hoeft niet: bij een strip van 8 W
per meter trekken vier stukken zo'n 0,3 A, de hele omtrek 0,8 A (kijk naar het
vermogen per meter van de uwe).

Geen adresseerbare RGB-leds (WS2812, „NeoPixel") voor dit licht. Hun wit
bestaat uit drie smalle banden, rood, groen en blauw: het buisje en de
gedrukte kaart, gemaakt om op elkaar te lijken onder doorlopend wit licht,
laten zich niet meer zo goed vergelijken. En hun dimmen hakt het licht op, wat
strepen op de foto's laat.

**Bedrading.**

1. De `+` van de stukken naar 5 V.
2. De `-` van de stukken naar de drain van de MOSFET; de source van de MOSFET
   naar GND, dezelfde GND als het bord.
3. De gate van de MOSFET via de weerstand van 220 Ω naar de lichtpin (GPIO14
   op de Freenove, GPIO1 / D0 op de XIAO), en de 10 kΩ tussen gate en GND: die
   houdt het licht uit terwijl het bord opstart.

Een 5 V-relaismodule in plaats van de MOSFET werkt ook (pakket `light-relay`,
§3.5); en de voedingsprint van `pcb/` heeft zijn eigen MOSFET.

Vermijd „IRF520"-modules: die MOSFET is gemaakt voor 10 V op de gate, met de
3,3 V van het bord geleidt hij slecht. Houd het licht op 100 %: gedimd
flikkert een led en laat strepen op de foto's.

**Firmware.** Een kant-en-klare image (§4), of een YAML van vier pakketten:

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

**Wat u krijgt.** De pagina van het apparaat doet alles: instellen van de
opstelling, kalibratie, timers, meting, geschiedenis (§5 en §6). Home
Assistant ontvangt de waarden, met zijn entiteiten en zijn Lovelace-kaart
(§7). Wat zonder opties ontbreekt: zonder telefoon werken (scherm en knoppen),
het einde van een timer horen (geluid), weg van het stopcontact (accu).

## 3. Opties

Elke optie komt er apart bij: één ESPHome-pakket (een regel in de YAML), een
paar draden en, voor de zichtbare, een onderdeel of een optie van het
CAD-model.

| Optie | Wat ze oplevert | Onderdelen | ESPHome-pakket | CAD |
|---|---|---|---|---|
| [Ladeschakelaar](#31-ladeschakelaar-is-de-lade-dicht) | geen meting met open lade; de meting start bij het sluiten | een reedcontact en een magneet | `sled-switch` | uitsparingen in de kap en de lade (`sled_switch`) |
| [Scherm](#33-scherm) | test en waarde op het apparaat lezen | I2C-OLED 0,96", 0,91" of 1,3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | dek `09` en paneel `10` (`deck_screen`) |
| [Knoppen](#34-knoppen) | test kiezen, timers starten en meten zonder telefoon | 1 tot 3 drukknoppen, of een draaiknop | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | paneel `10` (`deck_buttons`) |
| [Accu](#35-accu-en-opladen) | geen stopcontact | LiPo 1S, lader, 5 V-omvormer | `battery` | bak `11` en laadaansluiting (`deck_battery`) |
| [Geluid](#36-geluid-piep-of-stem) | het einde van een timer horen | passieve zoemer, of I2S-versterker en luidspreker | `buzzer`, `speaker`, `voice-fr`, `voice-en` | dek `09` (`deck_sound`) |
| [Status-led](#37-status-led) | de toestand in één oogopslag | één adresseerbare RGB-led | `led-rgb` | paneel `10` (`deck_leds`) |
| [Geheugenkaart](#38-geheugenkaart) | de kalibratiefoto's en de laatste metingen bewaren | een microSD-kaart | `sd-card-freenove`, `sd-card-xiao` | |

De opties van het CAD-model (`sled_switch`, `deck_...`) worden gekozen bij het
draaien van het script dat de onderdelen maakt, zie
[`cad/README.md`](../../cad/README.md). De bestanden van de repository zijn die
van de standaardwaarden: ladeschakelaar, 0,96"-scherm, drie knoppen, één led,
zoemer, accu.

### 3.1 Ladeschakelaar: is de lade dicht?

Een schakelaar meldt of de lade helemaal ingeschoven is. Met open lade wordt
de meting geweigerd; sluit ze op een buisje dat op zijn timer wachtte, dan
start de meting vanzelf (instelling *Meten bij het sluiten van de lade*: nooit,
als een buisje klaar is, elke keer).

![Ladeschakelaar](../img/sled-switch.png)

*Het apparaat van achteren en van onderen gezien. 1: het reedcontact in zijn
uitsparing. 2: de groef van zijn draden. 3: de magneet onder de bodem van de
lade.*

**Onderdelen**: een glazen reedcontact van 2 x 14 mm, normaal open, met een
gevoeligheid van 10-15 AT: het gangbare onderdeel is de MKA-14103, per partij
verkocht; van Littelfuse de FLEX-14-10-15, met soepelere aansluitdraden. Een
schijfmagneet van neodymium 10 x 2 mm; twee dunne draden.

**Plaatsen.**

1. Lijm de magneet in de ronde uitsparing onder de bodem van de lade, aan de
   achterrand. Hij mag niet uitsteken: de lade schuift over de tafel.
2. Het reedcontact zit in de uitsparing van de achterwand van de kap. De
   uitsparing is naar buiten open en aan de kant van de kamer dicht: de wand
   blijft lichtdicht. Knip de aansluitdraden op 3 mm en soldeer aan elk een
   draad: het glas komt in het midden van de uitsparing, wat aan elk uiteinde
   die ruimte laat. De draad van de onderste aansluiting komt over het glas
   weer omhoog. Buig een aansluitdraad nooit vlak bij het glas (houd hem met
   een tang vast tussen het glas en de bocht): het glas barst.
3. Beide draden gaan de groef omhoog, over de kap en dan over de hoed, onder
   de rand van het dek door tot aan het deksel. Zwarte tape erover houdt ze op
   hun plaats.
4. Eén draad naar de pin van de schakelaar, de andere naar GND.

**Voor het lijmen** met een multimeter (doorgang) controleren dat de
schakelaar sluit met de lade ingeschoven en opent zodra ze een of twee
centimeter uitgetrokken is. Sluit hij niet, duw het reedcontact dan helemaal
onder in zijn uitsparing, of neem een grotere magneet (`mag_d`).

De schakelaar meldt dat de lade ingeschoven is, niet dat ze op de millimeter
dicht is: volgens de berekening sluit hij een paar millimeter voor de aanslag.
Blijft hij te ver gesloten, dan verkleint een minder gevoelig reedcontact
(15-20 AT) die marge.

**Pin**: standaard de pin van knop C (GPIO42 op de Freenove, GPIO4 op de
XIAO), dus hooguit twee knoppen met de schakelaar. Geef hem een andere vrije
pin met `sled_pin`. Niet GPIO0: een schakelaar die bij het inschakelen dicht
is, zou het bord niet laten opstarten.

**CAD**: `sled_switch` = 1 (standaard) maakt de uitsparing van het
reedcontact, de groef en de uitsparing van de magneet; 0 laat kap en lade
glad. De maten volgen uw onderdelen: `reed_l`, `reed_w`, `reed_depth` voor het
reedcontact, `mag_d`, `mag_t` voor de magneet, `sw_off` om het geheel langs de
wand te verschuiven. Een microschakelaar werkt voor de firmware ook, maar
daarvoor is niets getekend.

> De positie van de magneet ten opzichte van het reedcontact is berekend (de
> magneet zit 7 mm voor het reedcontact en 3,5 mm onder de bodem van zijn
> uitsparing), niet uitgeprobeerd: vandaar de controle met de multimeter. Een
> magneet van 8 x 2 mm zit dichter bij de grens.

### 3.2 Het bovendek

Scherm, knoppen, led en geluid worden gemonteerd op het **dek** (`09`), een
kap die op het deksel boven de elektronica staat, en op zijn **paneel**
(`10`), dat erop geschroefd wordt. Het dek verbergt ook de accu. Zonder dek
blijft het bord gewoon open in zijn houder.

![Bovendek, opengewerkt](../img/top-deck-exploded.png)

Niets te lijmen: het dek wordt gehouden door zijn rand om de hoed, het paneel
door vier zelftappende schroeven M3 x 8. Alles wordt op het paneel bedraad,
plat op tafel, voordat het vastgeschroefd wordt. Zestien panelen liggen
klaar om te printen in `cad/exports/stl/panels/`: elk scherm (geen, 0,96",
0,91", 1,3") met 0 tot 3 knoppen. Meet uw schermmodule voor het printen: de
printjes van deze kleine schermen verschillen van fabrikant tot fabrikant.
Nog vier hebben de draaiknop in plaats van de knoppen (`panel_*_knob.stl`).

### 3.3 Scherm

Een klein I2C-OLED-scherm toont de gekozen test, de timers en de waarde.

![Scherm 0,96"](../img/screen-096.png)

| Module | Pakket | CAD |
|---|---|---|
| 0,96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0,91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1,3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Bedrading**: VCC naar 3V3, GND, SDA en SCL (GPIO21 / GPIO47 op de Freenove,
GPIO5 / GPIO6 op de XIAO).

**CAD**: het printje van het 0,96"-scherm wordt met zijn vier gaten (20 x 22
mm uit elkaar) onder het venster op vier staanders zo hoog als zijn glas
geschroefd, met zelftappende schroeven M2 x 4: het glas ligt tegen het paneel.
De andere schermen zitten in een klein frame onder het venster, twee druppels
lijm houden ze vast.

### 3.4 Knoppen

Eén, twee of drie knoppen, of een draaiknop, om alles zonder telefoon te doen:
test kiezen, een timer starten, meten. Wat elke druk doet, staat in §6.

**Onderdelen**: drukknoppen tussen hun pin en GND (de pull-up is intern).
Mechanische toetsenbordschakelaars (type Cherry MX) zijn een goede keuze: ze
klikken in het paneel en nemen een toetskapje. Ronde paneeldrukknoppen van
12 mm werken ook (`deck_button_type` = 2). De draaiknop is een
draai-encoder met drukknop (EC11, KY-040), in plaats van de knoppen.

**De draaiknop op het paneel** (`deck_button_type` = 3, de standaard): zijn
bus gaat door een gat van 7,4 mm en zijn moer zet hem van boven vast. Eronder
vangt een ondiepe ring zijn kleine anti-draainok op, hoe hij ook gedraaid is
(`enc_lug_r`, 6 mm van de as: controleer de jouwe, of knip de nok af en zet
`enc_lug_depth` = 0). Zijn lichaam hangt 12 mm onder het paneel, zonder iets
in het dek te raken.

![Paneel met het scherm en de draaiknop, van onderen](../img/panel-knob.png)

*Van onderen. 1 staanders van het schermprintje, 2 schermprintje, 3 draaiknop,
4 ring van zijn nok rond het gat van zijn bus.*

**De draaiknop bedraden.** Een kale EC11 heeft drie pinnen aan de ene kant en
twee aan de andere. Van de drie gaat de middelste (C) naar GND en de twee
andere (A, B) naar de pinnen van de tabel; de twee pinnen aan de andere kant
zijn de drukknop, één naar GND en één naar de pin van knop A. Geen weerstand
nodig, de pull-ups zijn intern. Op een KY-040-module: `CLK` is A, `DT` is B,
`SW` de drukknop, `GND` naar GND, en `+` naar 3,3 V, nooit naar 5 V (zijn
pull-upweerstanden zouden 5 V op de pinnen van de ESP32 zetten); `+` kan ook
los blijven.

Eén klik moet één test verder gaan. Slaat een klik een test over of doet hij
om de andere keer niets, stel dan `encoder_resolution` in: `"1"` (standaard)
voor de gangbare EC11 met 20 klikken en 20 pulsen per omwenteling en voor de
KY-040, `"2"` voor de EC11 met 30 klikken en 15 pulsen. Loopt de lijst
achterstevoren, wissel dan de draden A en B om (of `encoder_a_pin` en
`encoder_b_pin`).

| | Freenove | XIAO | Pakket |
|---|---|---|---|
| Knop A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Draaiknop A / B (zijn drukknop is knop A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

Voor een eerste probeersel met de Freenove zonder solderen, bord op tafel:
`button_a_pin: GPIO0` (de BOOT-knop van het bord) met `buttons-1`. Zodra het
bord in zijn houder zit, ligt deze knop onderaan.

Een USB-macropad met drie toetsen is niet bruikbaar: het is een
USB-toetsenbord, en de firmware heeft geen USB-toetsenbordhost. Drie
toetsenbordschakelaars aan GPIO's voelen hetzelfde aan.

**CAD**: `deck_buttons` (0 tot 3) en `deck_button_type`.

### 3.5 Accu en opladen

Op een accu gaat het apparaat overal heen. Het pakket `battery` meldt het
accuniveau en brengt de diepe slaap mee (pakket `sleep`): het apparaat slaapt
na vijf minuten zonder activiteit (`sleep_after`, te wijzigen in het menu,
*Settings > Sleep after*, of op de pagina), als in het menu *Power off* wordt
gekozen en als de accu leeg is (`battery_empty`, 3,35 V). Knop A (het indrukken
van de draaiknop) wekt het, dus er is minstens één knop of de draaiknop nodig,
op een RTC-pin (GPIO0 tot GPIO21). Uit zichzelf slaapt het nooit tijdens een
meting, een timer, een wachtend flesje, een vraag op het scherm of met het menu
open. *Power off* laat het toch slapen, na bevestiging: lopende timers gaan
verloren, zoals bij elke herstart. Het pakket `sleep` alleen geeft de diepe
slaap zonder accuniveau.

In slaap verbruikt de ESP32-S3 zo'n tien µA en is het scherm uit, maar wat
gevoed blijft, verbruikt door: de voedings-LED van het bord, die van een
relaismodule, de step-up, de regelaar van het scherm (enkele mA in totaal).
Voor een apparaat dat weken opgeborgen ligt: onderbreek de accu met een
schakelaar.

![Onder het dek](../img/top-deck-inside.png)

*Het dek open: de accu in zijn bak, de laadprint erachter, zijn USB-C-bus in
de achterwand, de step-up voor de camerakaart, het relais rechts.*

**De accu**: een platte LiPo van één cel (3,7 V). De bak is gemaakt voor een
103450 (52 x 35 x 10 mm, ongeveer 2000 mAh); `batt_l` en `batt_w` passen hem
aan een andere aan.

**Met het Freenove-bord**, dat geen lader heeft, zijn twee modules nodig:

- een **TP4056 USB-C-lader, met beveiliging** (28 x 17,5 mm);
- een **5 V-omvormer**: een MT3608, of een omvormer met een vaste uitgang van
  5 V en minstens 1 A.

Bedrading:

1. de accu op `B+` en `B-` van de lader;
2. `OUT+` en `OUT-` van de lader op de ingang van de omvormer;
3. de uitgang van de omvormer op `5V` en `GND` van het bord, en op de
   ledstrip;
4. voor het niveau: twee weerstanden van 100 kΩ in serie tussen `B+` en GND,
   hun middelpunt op GPIO2.

> **Stel de MT3608 in voordat het bord aangesloten wordt.** Zijn uitgang is
> instelbaar en kan 28 V bereiken: draai aan zijn schroefje met een multimeter
> op de uitgang tot die 5,0 tot 5,1 V aanwijst, en sluit pas dan aan. Een
> omvormer met vaste uitgang hoeft niet ingesteld te worden.

Te vermijden: „powerbank"-modules met de chip IP5306. Ze schakelen hun uitgang
uit wanneer er zo'n dertig seconden lang minder dan 50 mA getrokken wordt: in
slaap zou het apparaat zijn voeding verliezen en zou knop A het niet meer
wekken.

**Waar alles komt.** Met de Freenove heeft elke module een eigen onderdeel,
op het deksel gelijmd binnen een gegraveerde omtrek, en een kabelgoot
verbindt ze (`deck_power` = 1, de standaard):

![De voeding op het deksel, van boven gezien](../img/power-layout.png)

*Van boven, zonder dek. 1 USB-C-aansluiting (de bus van de laadprint),
2 laadprint, 3 accu, 4 step-up, 5 relais van het licht, 6 kabelgoot, 7 gat
voor de draden van de ledstrip, 8 camerakaart. Oranje: accukant (3,7 V); rood:
5 V; geel: ledstrip; blauw gestippeld: stuursignaal van het relais. Elke kleur
is een paar draden (`+` en GND), behalve het stuursignaal.*

![Hetzelfde in perspectief](../img/power-modules.png)

- **USB-C-aansluiting**: de bus van de laadprint zelf. Hij steekt iets uit
  de achterkant van de hoed, in een van onderen open uitsparing van het dek:
  het dek gaat eraf zonder hem te raken. Alles wordt erdoor gevoed en
  geladen. (`usbc_panel` = 1 brengt een paneelbus terug in een eigen deel,
  `13`, bedraad naar `IN+` / `IN-` van de laadprint.)
- **Laadprint**: in zijn vak achter de accu, bus naar achteren.
- **Step-up MT3608** (`14`, 30 x 17,5 mm): in een raam voor de camerakaart,
  onder het paneel. Zijn ingang (`VIN`, de kant van zijn eigen USB-C-bus, die
  ongebruikt blijft) links, naar de laadprint; zijn uitgang rechts; zijn
  trimpotmeter naar achteren.
- **Relais** (`15`): rechts van de camerakaart, pinnen `S + -` naar voren,
  schroefklem naar achteren. Voor een print met een gat in elke hoek (relais
  JQC3F, `relay_holes` = 4): vier staanders met een pen in elk gat; een druppel
  hete lijm houdt hem voorgoed vast. Zijn maten komen van een foto
  (26 x 34 mm, gaten 3 mm van de randen): **meet de print** voor je deel `15`
  print (`relay_w`, `relay_l`, `relay_hole_edge`). De smalle print met
  optocoupler en twee gaten is `relay_holes` = 2.
- **Kabelgoot** (`16`): één deel, van achter de accu naar de step-up en
  verder naar het relais. Lipjes houden de draden vast; waar nodig gaan ze
  over de wand eruit.
- **Draden van de ledstrip**: ze komen omhoog door een gat van 6 mm in het
  deksel, net achter de schroefklem van het relais (`led_cable` = 1), in
  plaats van achter uit de hoed te gaan.
- **Zoemer**: in zijn ring onder het dek, 20 mm van de rechterrand: hij blijft
  3 mm boven het relais.

**Bedrading** (de kleuren van de tekening):

1. niets te bedraden voor de USB: de bus van de laadprint is de aansluiting;
2. accu op `B+` / `B-`;
3. `OUT+` / `OUT-` van de laadprint op `VIN+` / `VIN-` van de step-up, door de
   goot;
4. `OUT+` / `OUT-` van de step-up (ingesteld op 5,0-5,1 V voor er iets wordt
   aangesloten) op `5V` en `GND` van de kaart, door de goot (deze twee pinnen
   zitten aan het eind van de linkerrij, USB-kant); en op `+` / `-` van het
   relais, en op zijn contact `COM`;
5. contact `NO` van het relais op de `+` van de strip; de `-` van de strip op
   GND;
6. `S` van het relais op de pin van het licht (GPIO14 op de Freenove);
7. spanningsdeler van de accu op GPIO2, zoals hierboven.

> **Met een paneelbus** (`usbc_panel` = 1): gebeurt er niets met een
> USB-C-lader en een C-C-kabel, dan ontbreken aan de bus de weerstanden die
> een apparaat bij de lader aanmelden: neem een A-C-kabel, die werkt altijd.

**Relais in plaats van MOSFET.** Een relais doet alleen aan en uit, en het
klikt bij elke foto; zijn spoel trekt zo'n 70 mA zolang het licht aan is. In
de YAML vervangt het pakket `light-relay` het pakket `light`. De meeste van
deze modules schakelen in wanneer hun ingang hoog is; schakelt de uwe in bij
laag, zet dan `light_relay_inverted: "true"` en controleer dat het met de pin
op 3,3 V echt afvalt: sommige 5 V-modules blijven aan, en hebben dan een
transistor nodig.

**Een zoemer van 12 x 8,5 mm** is zeer waarschijnlijk een passieve magnetische
„12085"-zoemer van 16 ohm: hij heeft een transistor nodig (een S8050 of een
2N2222, 1 kohm in de basis, een diode 1N4148 over de zoemer), niet de pin
rechtstreeks.

**De hoofdprint** (`deck_power` = 2) zet alles op één print van 100 x 100 mm,
in [`pcb/`](../../pcb/README.md): lader, omvormer, uitschakeling (uit
verbruikt hij vrijwel niets), licht, zoemer, en ook het scherm en de
draaiknop, vlak onder het paneel. Alles wordt met de soldeerbout gesoldeerd;
lader en omvormer blijven de USB-C-modules TP4056 en MT3608, op pinnen
gesoldeerd. Het camerabord wordt er van onderen ingestoken, en het geheel
wordt op zes zuiltjes (`17`) geschroefd. Alleen de accu en de ledstrip worden
bedraad, elk op een eigen connector. Stel de omvormer in op 5,2 V voordat u
hem soldeert, en controleer de polariteit van de accustekker.

[**Onderdelenlijst**](parts.nl.md)

![De hoofdprint in de behuizing](../img/power-board-case.png)

Firmware: `main-board` vervangt `battery`, `sleep`, `power-latch` en `light`
(verwijder die, en ook `light-relay`). Het accuniveau staat rechtsboven op het
scherm, in *Settings > System*, in Home Assistant en op de kaart; met `led-rgb`
toont de led het bij het starten (groen, oranje, rood, wit op USB) en knippert
hij daarna rood als de accu bijna leeg is. Het is een schatting. Print `09`, `10`, `11` en `17` uit
`cad/exports/power-board/`; een al geprinte hoed kan blijven, alleen de
gegraveerde markeringen verschillen. De Gerber-bestanden en de onderdelenlijst
zijn klaar, maar er is nog geen print gemaakt: zie
[`pcb/README.md`](../../pcb/README.md).

**Met de XIAO** geen module: het bord heeft zijn eigen lader. De accu wordt
gesoldeerd op de soldeervlakken `BAT+` en `BAT-` onder het bord en laadt via
de USB-C-aansluiting van het bord, langzaam (ongeveer 100 mA: zo'n twintig uur
voor 2000 mAh, een accu van 500 tot 1000 mAh volstaat). Maar op accu levert de
XIAO geen 5 V meer: het licht heeft zijn eigen 5 V-omvormer nodig, tussen
`BAT+` en de `+` van de strip (vooraf ingesteld, zoals hierboven). Voor het
niveau is de spanningsdeler nog steeds nodig, op GPIO9 (D10); met de
geheugenkaart is die pin bezet: geef een andere op met `battery_pin`.

Zonder spanningsdeler betekent het getoonde niveau niets, maar de slaap werkt.

**CAD**: `deck_battery` = 1 (standaard) geeft de accubak, het vak van het
laderprintje (`chg_board_l`, `chg_board_w`) en de uitsparing van zijn
aansluiting achter in het dek; 2 geeft alleen de bak, voor de XIAO; 0 niets.
De bak (`11`) wordt op het deksel gelijmd, binnen zijn gegraveerde omtrek. Het
laderprintje schuift achter de accu, aansluiting naar achteren; de draden van
de accu gaan door de opening in de wand ertussen, de draden naar het bord over
de rechterwand van het vak, die daar lager is. De omvormer wordt ernaast met
dubbelzijdige tape vastgezet. Er is geen hoofdschakelaar.

### 3.6 Geluid: piep of stem

- **Passieve zoemer** (piëzo zonder oscillator), pakket `buzzer`: hij piept
  aan het einde van een timer, voor de herinneringen en bij elk resultaat.
  GPIO3 op de Freenove, GPIO43 (D6) op de XIAO.
- **Luidspreker**, pakket `speaker`, in plaats van de zoemer: een
  I2S-versterker MAX98357A en een kleine luidspreker (4 of 8 ohm, 28 mm). Het
  apparaat wordt een mediaspeler van Home Assistant, die het „Jodium is klaar
  voor de meting" kan laten zeggen (§7).
- **Stem zonder Home Assistant**, pakketten `voice-fr` en `voice-en`: dezelfde
  luidspreker, met zinnen die in de firmware bewaard zijn.

Zoemer of luidspreker: het een of het ander. Op de Freenove gebruikt de
versterker de pinnen van de geheugenkaartsleuf: luidspreker **of** kaart.

**CAD**: `deck_sound` = 1 (zoemer van 12 mm) of 2 (luidspreker van 28 mm): een
ring onder de bovenkant van het dek, achter gaatjes.

### 3.7 Status-led

Eén adresseerbare RGB-led toont de toestand van een afstand (de kleuren staan
in §6), pakket `led-rgb`. De Freenove heeft er een op het bord (GPIO48), maar
die is verborgen onder het dek: om hem te zien, bedraad er een in het gat van
het paneel. Op de XIAO: GPIO44 (D7).

Het gat van het paneel is 5,2 mm breed (`led_d`): het is gemaakt voor een
adresseerbare **doorsteek-led van 5 mm** (PL9823, APA106), van onderen
ingestoken. Een WS2812B-pixel op zijn kleine ronde printje (ongeveer 10 mm),
onder het gat gelijmd, werkt ook. Een staafje met 8 leds (51 x 10 mm) is te
lang voor het standaardpaneel: tussen het scherm en de derde knop blijft
22 mm over.

**Bedrading**: 5 V, GND, en de data-ingang (DIN) op de pin.

**Kleurvolgorde**: `rgb_led_order: RGB` voor een doorsteek-led van 5 mm;
`GRB`, de standaard, voor een WS2812. Met de verkeerde volgorde zijn rood en
groen verwisseld: een resultaat `ok` zou rood oplichten.

**CAD**: `deck_leds` = 0, 1 of 3 gaten.

### 3.8 Geheugenkaart

Met een microSD-kaart (FAT32) bewaart het apparaat de foto's van elke
kalibratie en de laatste metingen van elke test (§6). Op de Freenove gaat ze
in de sleuf van het bord (pakket `sd-card-freenove`); op de XIAO in de sleuf
van het Sense-uitbreidingsbord (pakket `sd-card-xiao`).

### 3.9 Pinnen, en wat niet samengaat

Standaardpinnen; elke pin is te wijzigen met een substitutie (`light_pin`,
`button_a_pin`, `sled_pin`, `battery_pin`…), zie §4.

| Functie | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Licht | GPIO14 | GPIO1 (D0) |
| Scherm SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Knop A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Draaiknop A / B (zijn drukknop is knop A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Ladeschakelaar | GPIO42 (de pin van knop C) | GPIO4 (de pin van knop C) |
| Zoemer | GPIO3 | GPIO43 (D6) |
| RGB-led | GPIO48 (op het bord) | GPIO44 (D7) |
| Accumeting | GPIO2 | GPIO9 (D10) |
| I2S-versterker LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Geheugenkaart | sleuf van het bord: GPIO38 / 39 / 40 | uitbreidingsbord: GPIO7 / 8 / 9 / 21 |

Wat niet samengaat:

- de ladeschakelaar en een derde knop (dezelfde pin), tenzij de schakelaar een
  andere pin krijgt;
- ladeschakelaar en draaiknop: het contact B van de draaiknop zit op diezelfde
  pin. Geef de ladeschakelaar een andere met `sled_pin`, bijvoorbeeld de pin van
  de accumeting als het niveau niet gemeten wordt (GPIO2 op de Freenove; GPIO9
  op de XIAO, die de geheugenkaart ook gebruikt);
- zoemer en luidspreker;
- op de Freenove luidspreker en geheugenkaart (dezelfde pinnen);
- op de XIAO bezet de geheugenkaart D8 tot D10: geen luidspreker en geen
  accumeting op deze pinnen.

ESPHome waarschuwt dat GPIO3 (de zoemer van de Freenove) een strapping-pin is:
onschuldig voor een uitgang die in rust laag is.

### 3.10 Onderdelenlijst, met referenties

Voor de hoofdprint (`deck_power` = 2) is er een eigen lijst: [**Onderdelenlijst**](parts.nl.md).

Referenties genoteerd in december 2026. Merkloze onderdelen (schermen,
lademodules, strips) veranderen van verkoper tot verkoper: controleer hun maten
voor het printen. Geen enkel is al met het apparaat uitgeprobeerd.

**Minimale opbouw**

| Onderdeel | Referentie | Aantal | Opmerkingen |
|---|---|---|---|
| Camerabord | Freenove ESP32-S3-WROOM CAM, ref. **FNK0085**; of Seeed Studio XIAO ESP32S3 Sense, ref. **113991115** | 1 | De 16 MB-variant van de Freenove (FNK0085B) werkt ook. De XIAO Sense komt met zijn camera en microSD-bord; zijn sensor is een OV2640 of een OV3660, afhankelijk van de partij |
| Ledstrip | witte **5 V** COB-strip („FCOB"), 320 leds/m, CRI 90 of meer, 4000 K, 8 mm breed; bijvoorbeeld SuperLightingLED FSLDRCOB-5V | 20 cm | vier stukken van 5 cm |
| MOSFET | **IRLZ44N** (behuizing TO-220); of een kant-en-klare module „dual AOD4184" (34 x 17 mm), geschakeld met 3,3 V | 1 | geen IRF520-module |
| Weerstanden | 220 Ω en 10 kΩ, 1/4 W | 1 + 1 | bij de IRLZ44N |
| Grijze referenties | neutraal grijs karton 18 % (grijskaart voor fotografen) | 2 vierkantjes van 20 mm | |
| Filament | mat zwart voor de kap, de lade en de hoed; mat wit voor de platen; naturel of wit voor de diffusor van 0,8 mm | | PLA of PETG |
| Voeding | USB-lader 5 V, 1 A of meer, en zijn USB-C-kabel | 1 | |
| Bordhouder | zelftappende schroeven M3 x 8; filament van 1,75 mm | 2 schroeven, 2 stukjes van 6 mm | de klem van het Freenove-bord; de paspennen van de houder |

**Opties**

| Optie | Onderdeel | Referentie | Aantal |
|---|---|---|---|
| Ladeschakelaar | reedcontact | **MKA-14103**, klasse 10-15 AT; of Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | magneet | neodymium N35, schijf van 10 x 2 mm | 1 |
| Bovendek | schroeven van het paneel | M3 x 8 zelftappend | 4 |
| Scherm | I2C-OLED-module met 4 pinnen | 0,96" SSD1306 128x64; of 0,91" SSD1306 128x32; of 1,3" SH1106 128x64 | 1 |
| Knoppen | toetsenbordschakelaars | Cherry MX of compatibel (Gateron, Kailh), plaatmontage, met hun toetskapjes | 1 tot 3 |
| | of ronde drukknoppen | **PBS-33B** (gat van 12 mm) | 1 tot 3 |
| | of draaiknop | encoder EC11, of module KY-040 (met zijn moer op het paneel, `deck_button_type` = 3) | 1 |
| Accu | accu | LiPo **103450**, 3,7 V, 2000 mAh, met beveiligingscircuit; bijvoorbeeld Jauch LP103450JH+PCM+PTC | 1 |
| | lader (Freenove) | **TP4056 USB-C-module met beveiliging** (chips TC4056A en DW01A), 28 x 17,5 mm: zijn bus is de aansluiting van het apparaat | 1 |
| | 5 V-omvormer | **MT3608**-module met USB-C-ingang, 30 x 17,5 mm (in te stellen), of vaste 5 V-step-up van 1 A of meer | 1 |
| | paneelaansluiting | **inklikbare vrouwelijke USB-C-aansluiting, 2 draden** (gat 13,5 x 5,45 mm, flens 17,7 x 9,4 mm) (alleen met `usbc_panel` = 1) | 1 |
| | in plaats van de MOSFET | **5 V-relaisprint, 1 kanaal**, met een gat in elke hoek (relais JQC3F-05VDC-C, pinnen S + -); of de smalle met optocoupler (SRD-05VDC-SL-C, 35,2 x 16,2 mm, pinnen V G T, `relay_holes` = 2) | 1 |
| | spanningsdeler | weerstanden van 100 kΩ | 2 |
| Geluid | zoemer | TDK **PS1240P02BT**: passieve piëzo van 12,2 x 6,5 mm, rechtstreeks op de pin | 1 |
| | of „12085"-zoemer | passieve magnetische zoemer van 12 x 8,5 mm, met transistor S8050 of 2N2222, 1 kΩ en diode 1N4148 | 1 |
| | of versterker en luidspreker | I2S-versterker **MAX98357A** (Adafruit 3006) en luidspreker van 28 mm, 8 Ω, 2 W | 1 + 1 |
| Status-led | adresseerbare led van 5 mm | **PL9823-F5** of **APA106-F5** (met `rgb_led_order: RGB`) | 1 |
| Geheugenkaart | microSD | hooguit 32 GB, geformatteerd in FAT32 | 1 |

Twee valkuilen: passieve elektromagnetische zoemers van 16 Ω (vaak met
opschrift „12085") trekken te veel voor een pin, ze hebben een transistor
nodig; en een accu zonder beveiligingscircuit mag niet gebruikt worden.

## 4. De firmware installeren

**Kant-en-klare image.** De releases bevatten vier images
(`freenove-oled096`, `freenove-oled091`, `xiao-oled096`, `xiao-oled091`),
elk met scherm, drie knoppen en zoemer (plus de status-led en de geheugenkaart
op de Freenove). Wat niet bedraad is, wordt genegeerd.

1. Sluit het bord via USB aan, open <https://web.esphome.io> (Chrome of Edge),
   *Connect*, *Install*, kies `reef-colorimeter-<image>.factory.bin`.
2. Geef het uw wifi op die pagina, of sla over: het apparaat opent dan zijn
   hotspot `reef-colorimeter-xxxxxx` en zijn pagina staat op
   <http://192.168.4.1>.
3. Home Assistant ontdekt het; het ESPHome-dashboard biedt aan het te
   *adopteren* en schrijft de YAML hieronder.

**Uw eigen YAML.** Kopieer [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
en houd de regels van wat u bedraad hebt. De pakketten van de opties staan
beschreven in §3. Elk is een kort becommentarieerd bestand in
`esphome/packages/`: open er een om te zien wat de optie doet en om haar aan te
passen (melodieën, drukduur, ledkleuren…).

## 5. Eerste instelling

Open de pagina van het apparaat: `http://<zijn adres>/`.

**Opstelling** (één keer). Zet de witte buisjesplaat in de kamer. Maak een
foto en plaats er dan de cirkel van het buisje, de witte zone en de
referentievlakjes (de grijze referenties) op. De belichtingsknop zoekt de
camera-instelling die de witte zone op het juiste niveau brengt en vergrendelt
die voor alle latere foto's. Opslaan.
*Clear the exposure* wist ze, om opnieuw te beginnen.

**Kalibratie** (één keer per test; opnieuw ongeveer één keer per jaar, of als
het licht veranderd is). Kies de test, schuif de kalibratieplaat met de kaart
van de test erin en fotografeer haar; zet het kader op de kaart (de
kleurvlakjes worden volgens de catalogus geplaatst, corrigeer zo nodig) en lees
de kleuren; zet de **lege** buisjesplaat terug en fotografeer haar. Optioneel:
buisjes met een bekende waarde vervangen de gedrukte kaart.

**Instellingen.** Het reeftank-aquarium, automatisch versturen,
reactietijden, herinneringen, geluiden. De knoppen en het kleine scherm zijn
daar nagebootst, om ze voor het bedraden uit te proberen.

## 6. Dagelijks gebruik

### Reactietimers

Elke test heeft zijn wachttijd tussen het laatste reagens en het aflezen (uit
de catalogus; zet uw eigen tijd in *Instellingen*). Start de timer van een
test wanneer u zijn laatste reagens toevoegt. Er lopen er meerdere tegelijk:

> Ik maak jodium klaar (20 min) en start zijn timer. Een minuut later maak ik
> nitraat klaar (9 min) en start zijn timer. Na 10 min piept het apparaat:
> **NO3 klaar**. Dat gaat als eerste de kamer in. Na 20 min: **I klaar**.

Als een reactie klaar is, piept het apparaat, pulseert de led geel, en tonen
het scherm en de kaart de test en selecteren hem. Blijft hij ongelezen, dan
herinnert het er elke minuut aan (standaard vijf keer).

![Timers](../img/page-timers.png)

### Meting en herkenning van de test

Kies de test, of laat **AUTO** staan: het buisje wordt op elke gekalibreerde
kaart gelezen en het apparaat houdt de tests waar zijn kleur bij past.

- Eén mogelijke test (het oranje van jodium): die.
- Meerdere tests met dezelfde tint (een lichtpaars is nitriet **of** nitraat):
  als alleen het buisje van een van beide op zijn timer wachtte, is het die.
  Anders **vraagt** het apparaat het: het toont de mogelijke tests met de
  waarde die elk zou geven.
- Geen enkele kaart past: de dichtstbijzijnde wordt als fout gemeld en er
  wordt niets verstuurd.

Elk resultaat is `ok`, `warning` of `error`; standaard wordt alleen `ok`
verstuurd.

### Drie beveiligingen

- **Lege kamer.** Bij elke kalibratie onthoudt het apparaat hoe de plaat
  zonder buisje eruitziet. Een meting die hetzelfde vindt, antwoordt „geen
  buisje" in plaats van een waarde (instelling *Lege kamer*, 0 om haar uit te
  schakelen).
- **Reactie klaar?** Met *Opnieuw lezen na* (bijvoorbeeld 30 s) wordt de kleur
  een tweede keer gelezen: de waarde is de tweede lezing, en een kleur die
  intussen veranderd is, maakt van het resultaat een `warning` („de kleur
  verandert nog"), dat niet verstuurd wordt. Standaard uit: het maakt de
  meting zoveel langer.
- **Ladeschakelaar** (optie van §3.1). Geen meting met open lade. Sluit ze op
  een buisje dat op zijn timer wachtte, dan start de meting vanzelf (*Meten bij
  het sluiten van de lade*: nooit, als een buisje klaar is, elke keer).

### Geheugenkaart

Met een microSD-kaart (optie van §3.8) bewaart het apparaat daarop de foto's
van **elke kalibratie** (de kaart van de test, de lege plaat) met haar bestand,
en de **laatste metingen van elke test** (standaard 20) met hun foto en alle
details van het aflezen. Bekijk ze op het tabblad *Debug* van de pagina, of
lees de kaart op een computer (`reef-colorimeter/measurements/<test>/`,
`.../calibrations/<test>/`). Zonder kaart verandert er niets: het flashgeheugen
bewaart wat het apparaat nodig heeft, en de laatste 10 metingen van alle
tests.

### Scherm en knoppen

| | 1 knop | 2 knoppen | 3 knoppen | draaiknop |
|---|---|---|---|---|
| Volgende test | korte druk | A kort | A kort | draaien |
| Vorige test | | | A lang | draaien |
| Meten / bevestigen | lange druk (0,7 s) | B kort | B kort | drukken |
| Timer van de getoonde test starten / stoppen | dubbele druk | B lang | C | lange druk |
| Terug (vraag laten vallen, een klaar buisje negeren, terug naar AUTO) | 3 s | A lang | B lang | 3 s |

**Na een resultaat**, zodra Home Assistant geantwoord heeft (een of twee
seconden, zie
[Waarden vastleggen, geassisteerd doseren](#waarden-vastleggen-geassisteerd-doseren)),
voegt het scherm de trend ten opzichte van de vorige waarde toe:
`ppb -10 (60)` betekent „10 lager dan de 60 van de vorige keer". Als een
doseerpomp een andere dosis voorstelt, staat op de onderste regel
`OK: dose 2.1>2.5`. **OK** opent dan de vraag (de pomp, de dosis die ze zou
nemen); **nog eens OK past ze toe**. Elke andere knop, of twee minuten zonder
antwoord, laat de pomp zoals ze is: het voorstel blijft openstaan in Home
Assistant. Is er niets te beantwoorden (`dose 2.1 confirmed`,
`suspect: test again`, of geen pomp op die parameter), dan bevestigt elke knop
het resultaat zoals voorheen.

Status-led: uit, niets te doen; blauw, meting bezig; geel pulserend, een
buisje is klaar; paars pulserend, een vraag: welke test? of deze dosis
toepassen?; groen, oranje, rood: resultaat `ok`, `warning`, `error`.

![Volgorde van de schermen](../img/screen-flow.svg)

*De volgorde van de schermen (met de draaiknop; voor knoppen, zie de tabel hierboven).*

### Het menu

De lijst met tests eindigt met **MENU**; **OK** opent het. In het menu:

| | 1 knop | 2 knoppen | 3 knoppen | draaiknop |
|---|---|---|---|---|
| Volgende / vorige regel | kort | A kort | A kort / A lang | draaien |
| Openen, uitvoeren | lang (0,7 s) | B kort | B kort | indrukken |
| Eén niveau terug | dubbel | B lang | C | lang indrukken |
| Menu verlaten | 3 s | A lang | B lang | 3 s |

Het sluit vanzelf na een minuut zonder knop.

Met de draaiknop stoppen de lijsten bij de eerste en de laatste regel; met
knoppen beginnen ze opnieuw.

![Overzicht van het menu](../img/menu-map.svg)

*De pagina's van het menu. Groen: voert uit en verlaat het menu. Oranje: voert uit en blijft. Grijs: alleen weergave. `*`: met het pakket `sleep` of `battery`. `< Back` gaat een niveau omhoog.*

![Pagina's van het menu](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, daarna de tests (per merk gegroepeerd boven 5)
├─ Timers         lopende (OK = annuleren), Start... om er een te starten
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  leeftijd van de kalibratie, ! na een jaar
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       versie, Restart
└─ Power off      diepe slaap, na bevestiging (sleep / battery)
```

*My tests* haalt een test uit de knoppen en het menu zonder zijn kalibratie
aan te raken; de pagina stelt het ook in (*Settings*, kolom *On the
device*). *Results > Send waiting* stuurt meteen de waarden die op Home
Assistant wachten, *Dose to confirm* opent de vraag van de pomp opnieuw. Een
kalibratie zet de kleurvlakken op een foto: het menu geeft alleen het adres
van de pagina. *Sleep after* en *Power off* zijn er alleen met het pakket
`sleep` of `battery`. De teksten van het scherm zijn Engels.

## 7. Home Assistant

**Entiteiten**: laatste waarde, laatste resultaat, status, reactietimers,
wachtende waarden, knop *Meten*, camera van de kamer, licht van de kamer (plus
led, accu, stem, firmware-update met hun opties).

Met het pakket `sleep` of `battery` zet de knop *Power off* het apparaat meteen
in slaapstand, zonder bevestiging: lopende timers gaan verloren. Tijdens een
meting doet hij niets. In slaapstand is het apparaat niet op het netwerk:
alleen knop A (de druk op de draaiknop) wekt het, niet Home Assistant.

Twee instellingen van het pakket `sleep` staan er ook: *Automatic sleep* (uit:
het apparaat slaapt alleen op verzoek) en *Sleep after*, 1 tot 120 minuten
zonder activiteit. Ze volgen het menu en de pagina.

De sensor *Status* gaat vlak voor de slaapstand naar `sleeping` en houdt die
waarde tot het apparaat terug is; verdwijnt het zonder te slapen (geen stroom), dan wordt het *niet beschikbaar*.

**Acties** (`esphome.<naam>_...`): `measure` (test: een id, `auto`, of leeg
voor de geselecteerde test), `timer_start` (test, seconds: 0 = de tijd van de
test), `timer_cancel`, `choose`, `discard`, `send_waiting`, `power_off`, `dose_answer`
(advice: de id van een voorgestelde dosis zoals `get_state` die geeft; apply:
true om ze op de pomp in te stellen, false om ze te laten openstaan),
`get_state`.

**Gebeurtenissen**: `esphome.reef_colorimeter_measurement` (test, parameter,
value, unit, status, time) en `esphome.reef_colorimeter_timer` (event:
started / finished / reminder, test, label, name).

### Lovelace-kaart

![Kaart](../img/card-timers.png)

Deze knop opent de kaart in de **Marketplace** van uw Home Assistant; daarna
*Installeren* en de pagina herladen:

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Vóór Home Assistant 2026.11 opent dezelfde knop HACS. De kaart is een aangepaste
repository: er is een GitHub-account nodig dat aan de Marketplace gekoppeld is.

Met de hand: kopieer `dist/reef-colorimeter-card.js` naar `config/www/`, voeg
`/local/reef-colorimeter-card.js` toe als dashboardbron (JavaScript-module).

De kaart vindt de colorimeters van Home Assistant zelf: hun naam, hun pagina en
hun statussensor. Zijn er meerdere, dan toont ze een lijst; om er één vast te
leggen, kies hem in de editor van de kaart, of in YAML:

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # optioneel
```

Ze toont de timers, start de meting, vraagt het als twee tests dezelfde kleur
hebben, en toont het laatste resultaat met zijn trend en de dosis die een pomp
ervan voorstelt (*Toepassen* / *Niet nu*, zie onder).

De knop ⏻ bovenaan zet het apparaat na bevestiging in slaapstand (pakket
`sleep` of `battery`).

**Opstelling en kalibratie vanaf de kaart.** De knop ◎ opent deze twee schermen
van de pagina in een venster. Ze lopen via Home Assistant: dat werkt met HTTPS
en buitenshuis, zonder het wachtwoord van de pagina te vragen.

![De voorgestelde dosis, op de kaart](../img/card-dose.png)

### Waarden vastleggen, geassisteerd doseren

Elke waarde wordt vastgelegd met `reeftank.water_test` (aquarium, parameter,
waarde, datum van de meting): stel het aquarium in de YAML in (`aquarium:`) of
in *Instellingen*. De chemiesensor van reeftank is waar andere integraties de
laatste test lezen.

**Het antwoord komt terug naar het apparaat.** In dezelfde aanroep zegt
reeftank hoe de waarde zich verhoudt tot de vorige, en vraagt het de
doseerpompen van dat aquarium wat ze ermee doen: een ReefDose-kop (integratie
redsea) of een Reefdoser EVO-kanaal (integratie aquamedic), of een Chihiros-kop (integratie reeftank), in **geassisteerd
doseren** op die parameter berekent zijn dosis opnieuw met de nieuwe waarde.
Scherm, pagina en Lovelace-kaart tonen dan:

- de **trend**: hoeveel de waarde veranderd is, omhoog of omlaag, en vanaf
  welke waarde (met haar datum op de pagina);
- voor elke pomp haar **huidige dosis en de voorgestelde** (bijvoorbeeld
  2,1 → 2,5 mL per dag), met een opmerking als de verandering begrensd werd door
  de eigen limiet van de pomp (standaard 20 %);
- of **dosis bevestigd** als de huidige dosis de juiste is, of **opnieuw
  testen** als de waarde niet past bij wat de geschiedenis van de pomp
  voorspelt: op een twijfelachtige waarde wordt geen dosis voorgesteld.

![De voorgestelde dosis, op de pagina](../img/page-dose.png)

**Ja of nee.** Er wordt niets aan een pomp veranderd zonder uw antwoord:

- **ja** (*Toepassen* op de pagina of de kaart, twee keer OK op het apparaat):
  de dosis wordt via `reeftank.dose_apply` op de pomp ingesteld, en het
  apparaat meldt of de pomp ze overgenomen heeft;
- **nee** (*Niet nu*, elke andere knop, of geen antwoord): er wordt niets
  verstuurd. Het voorstel blijft openstaan in Home Assistant, waar de eigen
  knop van de pomp *Voorgestelde dosis toepassen* blijft werken, en *Toch
  toepassen* blijft op de pagina en de kaart staan tot de volgende meting van
  die parameter.

Een voorstel dat niet meer het actuele is (intussen een nieuwere test
vastgelegd, een andere dosis op de pomp ingesteld) wordt geweigerd als u het
aanvaardt: er wordt niets toegepast en het apparaat meldt het. Meet opnieuw,
of kijk naar de pomp in Home Assistant.

Wat het vraagt: de integraties reeftank, redsea en aquamedic in een versie met
het dosisadvies (`reeftank.dose_advice` in *Ontwikkelhulpmiddelen > Acties*);
de pomp geplaatst in het reeftank-aquarium, in *geassisteerd doseren* op de
parameter, met haar sterkte en het watervolume bekend; en, zoals voor het
vastleggen van de waarden, het apparaat met toestemming om Home
Assistant-acties uit te voeren (een optie van het apparaat in de
ESPHome-integratie). Met een oudere reeftank wordt de waarde nog steeds
vastgelegd, zonder trend van Home Assistant en zonder dosis.

Zonder Home Assistant vergelijkt het apparaat met de laatste waarde die het
zelf voor die parameter bewaard heeft (de pagina zegt het); de waarden wachten
en worden bij het herverbinden verstuurd, en de dosis wordt dan voor de
laatste gevraagd.

Voor elke andere bestemming roept een automatisering op de gebeurtenis
`esphome.reef_colorimeter_measurement` de gewenste actie aan (bijvoorbeeld
`redsea.record_measurement`). In de YAML meldt de trigger `on_dose` van de
component wat een pomp geantwoord heeft en wat er van een voorstel geworden is
(een piep, een gesproken zin: zie `esphome/README.md`).

### Stem

Met het pakket `speaker` is het apparaat een mediaspeler van Home Assistant.
De blueprint `homeassistant/reef_colorimeter_voice.yaml` zegt aan het einde van
elke timer de zin van uw keuze („Jodium is klaar voor de meting"), met elke
tekst-naar-spraak, op elke luidspreker: die van het apparaat, of een slimme
speaker in de kamer als het apparaat alleen een zoemer heeft.

Zonder Home Assistant doen de pakketten `voice-fr` en `voice-en` hetzelfde met
zinnen die in de firmware bewaard zijn („Nitrate is ready for the
measurement"), één per gangbare parameter. De stem is een vrije synthesizer,
nogal mechanisch: `tools/make_voice.py` maakt ze opnieuw, en de bestanden in
`esphome/voice/` kunnen door uw eigen vervangen worden.

### MQTT

Het pakket `mqtt` publiceert daarnaast resultaten (`<naam>/measurement`) en
timers (`<naam>/timer`).

## 8. Bekende beperkingen

- Nooit op hardware geprobeerd: de kleurvolgorde van de JPEG-decoder (*Rood en
  blauw verwisselen* in Instellingen als de gelezen kleuren verkeerd zijn), de
  vergrendelde belichting, de knoptijden, het geluid en de I2S-versterker
  moeten nog bevestigd worden. Het pakket `speaker` en de andere opties van
  `test-all-options` zijn door ESPHome gevalideerd, niet gecompileerd.
- Kaartvlakken en reactietijden van de catalogus (jodium 20 min, nitraat
  9 min) zijn gemarkeerd als „niet gecontroleerd"; nitriet heeft geen tijd in
  de catalogus: zet uw eigen.
- De drempel van de lege kamer, de geheugenkaart, de ladeschakelaar en de
  opgenomen stem hebben ook nog geen hardware gezien.
- De uitsparingen van het reedcontact, de magneet en het laderprintje zijn
  getekend naar de gangbare maten van deze onderdelen, zonder ze in handen te
  hebben: meet de uwe voor het printen.
- De bordhouder volgt de maten die op één Freenove-bord gemeten zijn; die van
  de camera (hoogte van haar vierkante voet, diameter van haar ronde deel) zijn
  van foto's afgelezen. Hij is nog niet geprint: reken op aanpassingen na een
  eerste probeersel.
- Trend en voorgestelde dosis: gecontroleerd met de echte code van de drie
  integraties in een test-Home Assistant (een waarde vastgelegd, de
  ReefDose-kop en het Reefdoser-kanaal die antwoorden, de dosis ingesteld op
  een gesimuleerde pomp) en met het gesimuleerde apparaat voor de pagina en de
  kaart; de firmwarekant compileert maar heeft nooit met een echte Home
  Assistant gepraat, en er is op deze manier nooit een dosis op een echte pomp
  ingesteld. Controleer de eerste op de pomp.
- De pagina heeft standaard geen wachtwoord (`username` / `password` onder
  `reef_colorimeter:`). Iedereen die haar kan openen, kan een voorgestelde
  dosis aanvaarden.

## 9. Ontwikkeling

```
make -C test/host                    # colour reading, timers, buttons, simulated chamber
python3 tools/mock_device.py         # pretend device: the page on http://127.0.0.1:8765
python3 test/page/test_page.py       # the page in a browser (Playwright)
python3 test/page/test_card.py       # the Lovelace card, same
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # the assembly and use video (with Home Assistant and assisted dosing), one file per language (after freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
