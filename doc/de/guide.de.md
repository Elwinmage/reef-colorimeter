[← Zurück zur Hauptseite](README.de.md)

[<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/>](../en/guide.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/>](../fr/guide.fr.md) <img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/>](../es/guide.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/>](../it/guide.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/>](../nl/guide.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/>](../pl/guide.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>](../pt/guide.pt.md)

# Reef-Kolorimeter: Aufbau, Einrichtung und Verwendung

> Übersetzt aus der [englischen Anleitung](../en/guide.md); bei Abweichungen
> gilt diese.

Das Kolorimeter liest kolorimetrische Wassertests (Nitrat, Nitrit, Iod…)
anstelle des Auges: Die Küvette steht in einer geschlossenen Kammer, immer
unter demselben Licht, eine Kamera fotografiert sie und vergleicht ihre Farbe
mit der Farbskala des Tests, die einmal fotografiert wurde.

> **Stand.** Die Firmware kompiliert für beide Boards und ihre Logik wird auf
> einem Computer mit einer simulierten Kammer getestet, aber **noch nichts ist
> auf einem echten Board gelaufen**, und kein Teil wurde gedruckt. Siehe
> *Bekannte Grenzen*.

![Aufbau und Verwendung des Kolorimeters, 2 Minuten](../img/video-en.webp)

**Video (2 min, englische Untertitel):** die Kammer Teil für Teil
zusammengebaut, drei Küvetten gelesen, dann Home Assistant und die
assistierte Dosierung. Auch [mit französischen Untertiteln](../img/video-fr.webp).

## 1. Drei Arten der Verwendung

Dieselbe Firmware kann alle drei, gleichzeitig:

| | Was es braucht | Wie |
|---|---|---|
| **Allein** | ein Display und 1 bis 3 Tasten | Test wählen, Timer starten und mit den Tasten messen, den Wert am Display ablesen |
| **Mobil** | ein Telefon | das Gerät öffnet sein eigenes WLAN und liefert seine Seite: alles im Browser, ohne Home Assistant, ohne Netzwerk |
| **Home Assistant** | die ESPHome-Integration | Entitäten, Aktionen, Lovelace-Karte; Werte werden in reeftank gespeichert |

In allen drei Fällen gehen die Werte an Home Assistant, sobald es erreichbar
ist; sonst warten sie im Gerät (bis zu 50) und gehen mit ihrem Datum los,
wenn es wieder da ist. Ohne Netzwerk hat das Gerät keine Uhr: Die Seite gibt
ihm beim Öffnen die Uhrzeit des Telefons, und frühere Werte werden über ihr
Alter datiert, solange das Gerät nicht neu startet.

## 2. Der Minimalaufbau

Was es zum Messen braucht, und nichts weiter: die gedruckte Kammer, ein
Kamera-Board und eine Beleuchtung. Ohne Display und Tasten geschieht alles
über die Seite des Geräts (Telefon oder Computer) oder über Home Assistant.
Alles andere ist eine Option, jederzeit nachrüstbar (§3). Die Bezugsangaben
aller Teile stehen in §3.10.

| | Was es braucht |
|---|---|
| Board | ein **Freenove ESP32-S3-WROOM CAM** oder ein **Seeed XIAO ESP32S3 Sense**, über sein USB-Kabel versorgt |
| Licht | 20 cm **weißer 5-V-COB-LED-Streifen**, CRI 90 oder mehr, 4000 bis 5000 K, 8 mm breit, in vier Stücke zu 5 cm zu schneiden; ein Logic-Level-MOSFET zum Schalten (IRLZ44N oder ein Dual-AOD4184-Modul); zwei Widerstände, 220 Ω und 10 kΩ |
| Druckteile | die Haube `01`, die Schublade `02`, die Küvettenplatte `03`, die Kalibrierplatte jeder Testmarke (`04` Red Sea, `05` Colombo), der Diffusor `06`, der Hut `07`, der Board-Halter `08` und seine Klemme `12` |
| Kleinteile | zwei Quadrate von 20 mm aus mattem Graukarton (die Referenzfelder der Küvettenplatte), Kleber, zwei selbstschneidende Schrauben M3 x 8 (die Klemme), zwei Stücke 1,75-mm-Filament (die Passstifte des Halters) |

**Zusammenbau.** Die Haube steht auf dem Tisch, darauf der Diffusor, oben der
Hut, mit dem Licht innen in seinen Rahmen geklebt. Das Board sitzt in seinem
Halter, der auf den Deckel geklebt wird (siehe unten). Die Schublade wird mit
einer weißen Platte von vorn eingeschoben. Druck, Details und anzupassende
Maße: [`cad/README.md`](../../cad/README.md).

**Der Board-Halter** (Teile `08` und `12`, für das Freenove-Board).

![Der Board-Halter](../img/board-holder.png)

*Links der Halter auf dem Deckel; rechts das Board an seinem Platz. 1 Haken der
Antenne, 2 Tasche und Auflage der Kamera, 3 Flächen, auf denen die
Abschirmung und die USB-Buchsen aufliegen, 4 vordere Anschläge, 5 hintere
Anschläge, 6 Säulen der Klemme, 7 Passstifte, 8 Klemme.*

![Der Board-Halter, entlang des Boards geschnitten](../img/board-holder-section.png)

*Schnitt entlang des Boards, Antenne links. 1 Haken, 2 Kamera auf ihrer
Auflage, 3 Objektiv im Loch des Deckels, 4 Abschirmung des Moduls auf ihrer
Fläche, 5 USB-Buchse auf ihrer Fläche, 6 Lippe der Klemme auf der Rückseite
des Boards, 7 Passstift. Das große grüne Rechteck dahinter ist eine Stiftleiste.*

Das Board liegt **Kamera nach unten, Stifte nach oben**, USB-Buchsen nach
hinten. Die Abschirmung seines Moduls und seine beiden USB-Buchsen liegen auf
zwei Flächen des Halters auf; die Lötstellen der Stifte berühren nichts. Die
Kamera, lose am Ende ihres Flachkabels, geht hinunter in eine Tasche, deren
Boden ihre Auflage ist: Diese Tasche, nicht das Board, bringt das Objektiv
auf die Achse.

1. **Den Halter kleben.** Sein Umriss ist in den Deckel graviert, und zwei
   2-mm-Sacklöcher dort passen zu denen des Halters: Zwei Stücke
   1,75-mm-Filament von 6 mm Länge hineinstecken, sie halten den Halter an
   seinem Platz, während der Kleber anzieht. Die Tasche der Kamera liegt dann
   über dem Loch des Deckels.
2. **Das Board schräg halten**, USB-Ende etwa 30 Grad angehoben, und es der
   Länge nach schieben, bis die Antenne unter den beiden Haken ist.
3. **Das Board herunterklappen.** Die Kamera geht von der Seite der
   USB-Buchsen in ihre Tasche (die Tasche ist dafür auf dieser Seite 1,8 mm
   länger), und das Board landet zwischen seinen vier Anschlägen. Geht die
   Kamera, an ihrem Kabel hängend, nicht von selbst hinein, sie von der Seite
   des Halters führen, die offen ist. Die Speicherkarte kann in ihrem
   Steckplatz bleiben.
4. **Die Klemme aufschrauben**, auf ihre beiden Säulen, ihre Lippe auf der
   Rückseite des Boards zwischen den beiden Stiftleisten: zwei Schrauben
   M3 x 8, mit Gefühl. Die Lippe berührt das Board, bevor die Füße die Säulen
   berühren: Die Schrauben halten das Board.

Zum Herausnehmen: die beiden Schrauben, die Klemme, dann das USB-Ende anheben;
die Kabel können gesteckt bleiben. Die USB-Buchsen bleiben unter der Klemme
frei, und die Aussparung des Decks lässt ein Kabel an jede von beiden.

Die Tasten BOOT und RST des Boards sowie seine LEDs liegen dann unten, außer
Reichweite. Das Board vor dem Einbau flashen, oder über die Buchse mit der
Aufschrift `USB-UART` auf der Rückseite des Boards (lesbar, wenn das Board
eingebaut ist), die es selbst in den Flash-Modus versetzen sollte; spätere
Updates laufen über WLAN.

> **Zwei Maße vor dem Druck prüfen.** Die Höhe des quadratischen Sockels der
> Kamera (`cam_sq_h`, 2,5 mm, nach einem Foto geschätzt): Die Auflage liegt
> 0,3 mm tiefer; bei einem höheren Sockel läge das Board auf der Kamera, bei
> einem niedrigeren hätte die Kamera Spiel. Und die Höhe der Abschirmung und
> der USB-Buchsen über dem Board (`comp_h`, 3,2 mm): Das Board flach auf einen
> Tisch legen, Kamera beiseite, beide müssen ihn gleichzeitig berühren.

Lose gelassen wird die Kamera von ihrer Tasche auf drei Seiten und von der
Abschirmung darüber gehalten; zu den USB-Buchsen hin bleiben 1,8 mm. Ein
Stück dünnes doppelseitiges Klebeband zwischen ihr und der Abschirmung nimmt
dieses Spiel weg: beim ersten Zusammenbau aufkleben, mit der Kamera in ihrer
Tasche, damit es an der richtigen Stelle hält.

Für das XIAO gibt es noch keinen Halter.

**Licht.** Vier Streifenstücke von 5 cm, an den Markierungen geschnitten, je
eins in der Mitte jeder Innenwand des Rahmens des Huts, parallel verbunden:
die `+` zusammen, die `-` zusammen. Es ist nicht nötig, den ganzen Rahmen zu
umrunden: Bei einem Streifen mit 8 W pro Meter ziehen vier Stücke etwa 0,3 A,
der ganze Umfang 0,8 A (die Leistung pro Meter des eigenen Streifens
nachsehen).

Keine adressierbaren RGB-LEDs (WS2812, „NeoPixel") für dieses Licht. Ihr Weiß
besteht aus drei schmalen Bändern, Rot, Grün und Blau: Küvette und gedruckte
Farbskala, gemacht, um sich unter durchgehend weißem Licht zu gleichen, lassen
sich nicht mehr so gut vergleichen. Und ihr Dimmen zerhackt das Licht, was
Streifen auf den Bildern hinterlässt.

**Verdrahtung.**

1. Das `+` der Stücke an 5 V.
2. Das `-` der Stücke an den Drain des MOSFET; die Source des MOSFET an GND,
   dieselbe GND wie das Board.
3. Das Gate des MOSFET über den 220-Ω-Widerstand an den Licht-Pin (GPIO14
   beim Freenove, GPIO1 / D0 beim XIAO), und die 10 kΩ zwischen Gate und GND:
   Sie halten das Licht aus, solange das Board startet.

Ein 5-V-Relaismodul statt des MOSFET geht auch (Paket `light-relay`, §3.5);
und die Stromversorgungsplatine in `pcb/` hat ihren eigenen MOSFET.

„IRF520"-Module meiden: Dieser MOSFET ist für 10 V am Gate gebaut, mit den
3,3 V des Boards leitet er schlecht. Das Licht auf 100 % lassen: Gedimmt
flackert eine LED und hinterlässt Streifen auf den Bildern.

**Firmware.** Ein fertiges Image (§4) oder ein YAML aus vier Paketen:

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

**Was man bekommt.** Die Seite des Geräts kann alles: Einrichtung der Station,
Kalibrierung, Timer, Messung, Verlauf (§5 und §6). Home Assistant erhält die
Werte, mit seinen Entitäten und seiner Lovelace-Karte (§7). Was ohne Optionen
fehlt: auf das Telefon verzichten (Display und Tasten), das Ende eines Timers
hören (Ton), weg von der Steckdose (Akku).

## 3. Optionen

Jede Option wird für sich hinzugefügt: ein ESPHome-Paket (eine Zeile im YAML),
ein paar Drähte und, für die sichtbaren, ein Teil oder eine Option des
CAD-Modells.

| Option | Was sie bringt | Teile | ESPHome-Paket | CAD |
|---|---|---|---|---|
| [Schubladenschalter](#31-schubladenschalter-ist-die-schublade-zu) | keine Messung bei offener Schublade; die Messung startet beim Schließen | ein Reedkontakt und ein Magnet | `sled-switch` | Taschen in Haube und Schublade (`sled_switch`) |
| [Display](#33-display) | Test und Wert am Gerät ablesen | I2C-OLED 0,96", 0,91" oder 1,3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | Deck `09` und Blende `10` (`deck_screen`) |
| [Tasten](#34-tasten) | Test wählen, Timer starten und ohne Telefon messen | 1 bis 3 Taster oder ein Drehknopf | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | Blende `10` (`deck_buttons`) |
| [Akku](#35-akku-und-laden) | keine Steckdose | LiPo 1S, Lader, 5-V-Wandler | `battery` | Halter `11` und Ladebuchse (`deck_battery`) |
| [Ton](#36-ton-piepen-oder-stimme) | das Ende eines Timers hören | passiver Summer oder I2S-Verstärker und Lautsprecher | `buzzer`, `speaker`, `voice-fr`, `voice-en` | Deck `09` (`deck_sound`) |
| [Status-LED](#37-status-led) | der Zustand auf einen Blick | eine adressierbare RGB-LED | `led-rgb` | Blende `10` (`deck_leds`) |
| [Speicherkarte](#38-speicherkarte) | die Kalibrierfotos und die letzten Messungen aufbewahren | eine microSD-Karte | `sd-card-freenove`, `sd-card-xiao` | |

Die Optionen des CAD-Modells (`sled_switch`, `deck_...`) werden beim Ausführen
des Skripts gewählt, das die Teile erzeugt, siehe
[`cad/README.md`](../../cad/README.md). Die Dateien im Repository sind die der
Standardwerte: Schubladenschalter, 0,96"-Display, drei Tasten, eine LED,
Summer, Akku.

### 3.1 Schubladenschalter: Ist die Schublade zu?

Ein Schalter meldet, ob die Schublade ganz eingeschoben ist. Bei offener
Schublade wird die Messung verweigert; schließt sie sich über einer Küvette,
die auf ihren Timer wartete, startet die Messung von selbst (Einstellung
*Beim Schließen der Schublade messen*: nie, wenn eine Küvette fertig ist,
jedes Mal).

![Schubladenschalter](../img/sled-switch.png)

*Das Gerät von hinten und von unten gesehen. 1: der Reedkontakt in seiner
Tasche. 2: die Nut seiner Drähte. 3: der Magnet unter dem Schubladenboden.*

**Teile**: ein Glas-Reedkontakt 2 x 14 mm, Schließer, mit einer
Empfindlichkeit von 10-15 AT: das übliche Teil ist der MKA-14103, in Packungen
verkauft; von Littelfuse der FLEX-14-10-15 mit biegsameren Anschlüssen. Ein
Neodym-Scheibenmagnet 10 x 2 mm; zwei dünne Drähte.

**Einbau.**

1. Den Magneten in die runde Tasche unter dem Schubladenboden kleben, an
   dessen hinterer Kante. Er darf nicht überstehen: Die Schublade gleitet auf
   dem Tisch.
2. Der Reedkontakt sitzt in der Tasche der Rückwand der Haube. Die Tasche ist
   nach außen offen und zur Kammer hin geschlossen: Die Wand bleibt
   lichtdicht. Die Anschlüsse auf 3 mm kürzen und an jeden einen Draht löten:
   Das Glas kommt in die Mitte der Tasche, was an jedem Ende diesen Platz
   lässt. Der Draht des unteren Anschlusses wird über das Glas
   zurückgeführt. Einen Anschluss nie direkt am Glas biegen (mit einer Zange
   zwischen Glas und Biegung halten): Das Glas springt.
3. Beide Drähte laufen die Nut hinauf, über die Haube, dann über den Hut,
   unter der Schürze des Decks durch bis zum Deckel. Schwarzes Klebeband
   darüber hält sie.
4. Ein Draht an den Pin des Schalters, der andere an GND.

**Vor dem Kleben** mit einem Multimeter (Durchgang) prüfen, dass der Schalter
bei eingeschobener Schublade schließt und öffnet, sobald sie ein oder zwei
Zentimeter herausgezogen ist. Schließt er nicht, den Reedkontakt ganz nach
unten in seine Tasche schieben oder einen größeren Magneten nehmen (`mag_d`).

Der Schalter meldet, dass die Schublade eingeschoben ist, nicht dass sie auf
den Millimeter geschlossen ist: Nach der Rechnung schließt er einige
Millimeter vor dem Anschlag. Bleibt er zu weit geschlossen, verkleinert ein
weniger empfindlicher Reedkontakt (15-20 AT) diesen Spielraum.

**Pin**: standardmäßig der Pin von Taste C (GPIO42 beim Freenove, GPIO4 beim
XIAO), also höchstens zwei Tasten mit dem Schalter. Mit `sled_pin` einen
anderen freien Pin geben. Nicht GPIO0: Ein beim Einschalten geschlossener
Schalter würde das Board am Starten hindern.

**CAD**: `sled_switch` = 1 (Standard) schneidet die Tasche des Reedkontakts,
die Nut und die Tasche des Magneten; 0 lässt Haube und Schublade glatt. Die
Maße folgen den eigenen Teilen: `reed_l`, `reed_w`, `reed_depth` für den
Reedkontakt, `mag_d`, `mag_t` für den Magneten, `sw_off`, um das Ganze entlang
der Wand zu verschieben. Ein Mikroschalter geht für die Firmware auch, aber für
ihn ist nichts gezeichnet.

> Die Lage des Magneten zum Reedkontakt ist berechnet (der Magnet liegt 7 mm
> vor dem Reedkontakt und 3,5 mm unter dem Boden seiner Tasche), nicht
> ausprobiert: daher die Prüfung mit dem Multimeter. Ein Magnet von 8 x 2 mm
> liegt näher an der Grenze.

### 3.2 Das obere Deck

Display, Tasten, LED und Ton werden auf dem **Deck** (`09`) montiert, einer
Abdeckung, die auf dem Deckel über der Elektronik steht, und auf seiner
**Blende** (`10`), die darauf geschraubt wird. Das Deck verdeckt auch den
Akku. Ohne Deck bleibt das Board einfach offen in seinem Halter.

![Oberes Deck, Explosionsansicht](../img/top-deck-exploded.png)

Nichts zu kleben: Das Deck hält mit seiner Schürze um den Hut, die Blende mit
vier selbstschneidenden Schrauben M3 x 8. Alles wird auf der Blende
verdrahtet, flach auf dem Tisch, bevor sie aufgeschraubt wird. Sechzehn
Blenden liegen druckfertig in `cad/exports/stl/panels/`: jedes Display (keins,
0,96", 0,91", 1,3") mit 0 bis 3 Tasten. Das eigene Displaymodul vor dem Druck
messen: Die Platinen dieser kleinen Displays unterscheiden sich von Hersteller
zu Hersteller.
Vier weitere tragen den Drehknopf statt der Tasten (`panel_*_knob.stl`).

### 3.3 Display

Ein kleines I2C-OLED-Display zeigt den gewählten Test, die Timer und den Wert.

![0,96"-Display](../img/screen-096.png)

| Modul | Paket | CAD |
|---|---|---|
| 0,96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0,91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1,3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Verdrahtung**: VCC an 3V3, GND, SDA und SCL (GPIO21 / GPIO47 beim Freenove,
GPIO5 / GPIO6 beim XIAO).

**CAD**: Die Platine des 0,96"-Displays wird mit ihren vier Löchern (Abstand
20 x 22 mm) unter dem Fenster auf vier Säulen von der Höhe ihres Glases
geschraubt, mit selbstschneidenden Schrauben M2 x 4: Das Glas liegt an der
Blende an. Die anderen Displays sitzen in einem kleinen Rahmen unter dem
Fenster, zwei Tropfen Kleber halten sie.

### 3.4 Tasten

Eine, zwei oder drei Tasten oder ein Drehknopf, um alles ohne Telefon zu
erledigen: Test wählen, einen Timer starten, messen. Was jeder Druck bewirkt,
steht in §6.

**Teile**: Taster zwischen ihrem Pin und GND (der Pull-up ist intern).
Mechanische Tastaturschalter (Typ Cherry MX) sind eine gute Wahl: Sie rasten
in die Blende ein und nehmen eine Tastenkappe auf. Runde 12-mm-Einbautaster
gehen auch (`deck_button_type` = 2). Der Drehknopf ist ein Drehgeber mit
Taster (EC11, KY-040), statt der Tasten.

**Der Drehknopf an der Blende** (`deck_button_type` = 3, der Standard): Seine
Gewindebuchse geht durch ein 7,4-mm-Loch, seine Mutter zieht ihn von oben
fest. Darunter nimmt ein flacher Ring seinen kleinen Verdrehschutz-Zapfen auf,
wie auch immer er gedreht ist (`enc_lug_r`, 6 mm von der Achse: an Ihrem
prüfen, oder den Zapfen abschneiden und `enc_lug_depth` = 0 setzen). Sein
Körper hängt 12 mm unter der Blende, ohne etwas im Deck zu berühren.

![Blende mit Display und Drehknopf, von unten](../img/panel-knob.png)

*Von unten. 1 Säulen der Displayplatine, 2 Displayplatine, 3 Drehknopf, 4 Ring
seines Zapfens um das Loch seiner Buchse.*

**Den Drehknopf verdrahten.** Ein nackter EC11 hat drei Pins auf einer Seite
und zwei auf der anderen. Von den dreien geht der mittlere (C) an GND und die
beiden anderen (A, B) an die Pins der Tabelle; die beiden Pins der anderen
Seite sind der Taster, einer an GND und einer an den Pin von Taste A. Kein
Widerstand nötig, die Pull-ups sind intern. Bei einem KY-040-Modul: `CLK` ist
A, `DT` ist B, `SW` der Taster, `GND` an GND und `+` an 3,3 V, nie an 5 V
(seine Pull-up-Widerstände würden 5 V an die Pins des ESP32 legen); `+` kann
auch unbeschaltet bleiben.

Ein Rasten muss genau einen Test weiterschalten. Springt ein Rasten über
einen Test oder bewirkt es jedes zweite Mal nichts, `encoder_resolution`
setzen: `"1"` (Standard) für den üblichen EC11 mit 20 Rasten und 20 Impulsen
pro Umdrehung und für den KY-040, `"2"` für den EC11 mit 30 Rasten und 15
Impulsen. Läuft die Liste rückwärts, die Drähte A und B tauschen (oder
`encoder_a_pin` und `encoder_b_pin`).

| | Freenove | XIAO | Paket |
|---|---|---|---|
| Taste A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Drehknopf A / B (sein Taster ist Taste A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

Für einen ersten Versuch mit dem Freenove ohne Löten, Board auf dem Tisch:
`button_a_pin: GPIO0` (die BOOT-Taste des Boards) mit `buttons-1`. Sobald das
Board in seinem Halter ist, liegt diese Taste unten.

Ein USB-Makropad mit drei Tasten ist nicht verwendbar: Es ist eine
USB-Tastatur, und die Firmware hat keinen USB-Tastatur-Host. Drei an GPIOs
verdrahtete Tastaturschalter fühlen sich genauso an.

**CAD**: `deck_buttons` (0 bis 3) und `deck_button_type`.

### 3.5 Akku und Laden

Mit Akku geht das Gerät überallhin. Das Paket `battery` meldet den Ladestand
und bringt den Tiefschlaf mit (Paket `sleep`): Das Gerät schläft nach fünf
Minuten Untätigkeit ein (`sleep_after`, im Menü unter *Settings > Sleep after*
oder auf der Seite änderbar), wenn im Menü *Power off* gewählt wird und wenn
der Akku leer ist (`battery_empty`, 3,35 V). Taste A (der Druck auf den
Drehknopf) weckt es, also braucht es mindestens eine Taste oder den Drehknopf,
an einem RTC-Pin (GPIO0 bis GPIO21). Von selbst schläft es nie während einer
Messung, eines Timers, einer wartenden Küvette, einer Frage auf dem Display
oder bei offenem Menü. *Power off* legt es trotzdem schlafen, nach
Bestätigung: Laufende Timer gehen verloren, wie bei jedem Neustart. Das Paket
`sleep` allein gibt den Tiefschlaf ohne Akkustand.

Im Schlaf braucht der ESP32-S3 etwa zehn µA und das Display ist aus, aber was
versorgt bleibt, verbraucht weiter: die Power-LED der Platine, die eines
Relaismoduls, der Aufwärtswandler, der Regler des Displays (einige mA
insgesamt). Für ein Gerät, das wochenlang liegt, den Akku mit einem Schalter
trennen.

![Unter dem Deck](../img/top-deck-inside.png)

*Das Deck offen: der Akku in seiner Schale, die Ladeplatine dahinter, ihre
USB-C-Buchse in der Rückwand, der Aufwärtswandler vor der Kameraplatine, das
Relais rechts.*

**Der Akku**: ein flacher einzelliger LiPo (3,7 V). Der Halter ist für einen
103450 gemacht (52 x 35 x 10 mm, etwa 2000 mAh); `batt_l` und `batt_w` passen
ihn an einen anderen an.

**Mit dem Freenove-Board**, das keinen Lader hat, braucht es zwei Module:

- einen **TP4056-USB-C-Lader mit Schutzschaltung** (28 x 17,5 mm);
- einen **5-V-Aufwärtswandler**: einen MT3608 oder einen Wandler mit festem
  5-V-Ausgang und mindestens 1 A.

Verdrahtung:

1. der Akku an `B+` und `B-` des Laders;
2. `OUT+` und `OUT-` des Laders an den Eingang des Wandlers;
3. der Ausgang des Wandlers an `5V` und `GND` des Boards und an den
   LED-Streifen;
4. für den Ladestand: zwei 100-kΩ-Widerstände in Reihe zwischen `B+` und GND,
   ihr Mittelpunkt an GPIO2.

> **Den MT3608 einstellen, bevor das Board angeschlossen wird.** Sein Ausgang
> ist einstellbar und kann 28 V erreichen: Seine Schraube mit einem Multimeter
> am Ausgang drehen, bis er 5,0 bis 5,1 V anzeigt, und erst dann anschließen.
> Ein Wandler mit festem Ausgang braucht keine Einstellung.

Zu meiden: „Powerbank"-Module mit dem Chip IP5306. Sie schalten ihren Ausgang
ab, wenn etwa dreißig Sekunden lang weniger als 50 mA gezogen werden: Im
Schlaf würde das Gerät seine Versorgung verlieren, und Taste A würde es nicht
mehr wecken.

**Wo alles hinkommt.** Mit dem Freenove hat jedes Modul sein eigenes Teil,
auf den Deckel in einen gravierten Umriss geklebt, und ein Kabelkanal
verbindet sie (`deck_power` = 1, der Standard):

![Stromversorgung auf dem Deckel, von oben](../img/power-layout.png)

*Von oben, ohne Deck. 1 USB-C-Anschluss (die Buchse der Ladeplatine),
2 Ladeplatine, 3 Akku, 4 Aufwärtswandler, 5 Relais der Beleuchtung,
6 Kabelkanal, 7 Loch für die Drähte des LED-Streifens, 8 Kameraplatine.
Orange: Akkuseite (3,7 V); rot: 5 V; gelb: LED-Streifen; blau gestrichelt:
Steuerung des Relais. Jede Farbe ist ein Drahtpaar (`+` und GND), außer der
Steuerung.*

![Dasselbe in Perspektive](../img/power-modules.png)

- **USB-C-Anschluss**: die Buchse der Ladeplatine selbst. Sie ragt etwas über
  die Rückseite des Hutes hinaus, in eine unten offene Kerbe des Decks: Das
  Deck lässt sich abnehmen, ohne sie zu berühren. Alles wird über sie versorgt
  und geladen. (`usbc_panel` = 1 bringt eine Einbaubuchse in einem eigenen
  Teil, `13`, zurück, an `IN+` / `IN-` der Ladeplatine verdrahtet.)
- **Ladeplatine**: in ihrer Tasche hinter dem Akku, Buchse nach hinten.
- **Aufwärtswandler MT3608** (`14`, 30 x 17,5 mm): in einem Rahmen vor der
  Kameraplatine, unter dem Bedienfeld. Sein Eingang (`VIN`, das Ende mit seiner
  eigenen USB-C-Buchse, die unbenutzt bleibt) links, zur Ladeplatine hin; sein
  Ausgang rechts; sein Trimmer nach hinten.
- **Relais** (`15`): rechts der Kameraplatine, Stifte `S + -` nach vorn,
  Schraubklemme nach hinten. Für eine Platine mit einem Loch in jeder Ecke
  (Relais JQC3F, `relay_holes` = 4): vier Säulen mit einem Zapfen in jedem
  Loch; ein Tropfen Heißkleber hält sie endgültig. Ihre Maße stammen von einem
  Foto (26 x 34 mm, Löcher 3 mm von den Rändern): **die Platine messen**, bevor
  Teil `15` gedruckt wird (`relay_w`, `relay_l`, `relay_hole_edge`). Die
  schmale Platine mit Optokoppler und zwei Löchern ist `relay_holes` = 2.
- **Kabelkanal** (`16`): ein Teil, von hinter dem Akku zum Aufwärtswandler und
  weiter zum Relais. Laschen halten die Drähte; sie verlassen ihn, wo nötig,
  über die Wand.
- **Drähte des LED-Streifens**: Sie kommen durch ein 6-mm-Loch im Deckel nach
  oben, direkt hinter der Schraubklemme des Relais (`led_cable` = 1), statt
  hinten aus dem Hut zu gehen.
- **Summer**: in seinem Ring unter dem Deck, 20 mm vom rechten Rand: Er bleibt
  3 mm über dem Relais.

**Verdrahtung** (die Farben der Zeichnung):

1. für USB nichts zu verdrahten: Die Buchse der Ladeplatine ist der Anschluss;
2. Akku an `B+` / `B-`;
3. `OUT+` / `OUT-` der Ladeplatine an `VIN+` / `VIN-` des Aufwärtswandlers,
   durch den Kanal;
4. `OUT+` / `OUT-` des Aufwärtswandlers (vor jedem Anschluss auf 5,0-5,1 V
   eingestellt) an `5V` und `GND` der Platine, durch den Kanal (diese beiden
   Stifte liegen am Ende der linken Reihe, USB-Seite); und an `+` / `-` des
   Relais und an seinen Kontakt `COM`;
5. Kontakt `NO` des Relais an das `+` des Streifens; das `-` des Streifens an
   GND;
6. `S` des Relais an den Pin der Beleuchtung (GPIO14 auf der Freenove);
7. Spannungsteiler des Akkus an GPIO2, wie oben.

> **Mit einer Einbaubuchse** (`usbc_panel` = 1): Passiert mit einem
> USB-C-Ladegerät und einem C-C-Kabel nichts, fehlen der Buchse die
> Widerstände, die dem Ladegerät ein Gerät melden: ein A-C-Kabel nehmen, das
> funktioniert immer.

**Relais statt MOSFET.** Ein Relais kann nur ein und aus, und es klickt bei
jedem Bild; seine Spule zieht etwa 70 mA, solange das Licht an ist. Im YAML
ersetzt das Paket `light-relay` das Paket `light`. Die meisten dieser Module
schalten ein, wenn ihr Eingang high ist; schaltet das eigene bei low ein,
`light_relay_inverted: "true"` setzen und prüfen, dass es bei 3,3 V am Pin
wirklich abfällt: Manche 5-V-Module bleiben an und brauchen dann einen
Transistor.

**Ein Summer von 12 x 8,5 mm** ist höchstwahrscheinlich ein passiver
magnetischer „12085"-Summer mit 16 Ohm: Er braucht einen Transistor (einen
S8050 oder 2N2222, 1 kOhm in der Basis, eine Diode 1N4148 parallel zum
Summer), nicht den Pin direkt.

**Die Hauptplatine** (`deck_power` = 2) vereint alles auf einer Platine von
100 x 100 mm, in [`pcb/`](../../pcb/README.md): Lader, Aufwärtswandler,
Abschaltung (ausgeschaltet fast kein Verbrauch), Licht, Summer sowie Display
und Drehknopf, direkt unter der Blende. Alles wird mit dem Lötkolben gelötet;
Lader und Wandler bleiben die USB-C-Module TP4056 und MT3608, auf Stiften
angelötet. Das Kamera-Board wird von unten eingesteckt, die Platine auf sechs
Säulen (`17`) geschraubt. Nur Akku und LED-Streifen werden verdrahtet, jeder
an seinem Stecker. Den Wandler vor dem Einlöten auf 5,2 V einstellen und die
Polarität des Akkusteckers prüfen.

[**Stückliste**](parts.de.md)

![Die Hauptplatine im Gehäuse](../img/power-board-case.png)

Firmware: `main-board` ersetzt `battery`, `sleep`, `power-latch` und `light`
(diese und `light-relay` entfernen). Der Akkustand steht oben rechts auf dem
Display, unter *Settings > System*, in Home Assistant und auf der Karte; mit
`led-rgb` zeigt ihn die LED beim Start (grün, orange, rot, weiß an USB) und
blinkt rot, wenn der Akku fast leer ist. Es ist eine Schätzung. `09`, `10`, `11` und `17` aus
`cad/exports/power-board/` drucken; ein schon gedruckter Hut kann bleiben, nur
seine gravierten Markierungen sind anders. Gerber-Dateien und Stückliste sind
fertig, aber es wurde noch keine Platine hergestellt: siehe
[`pcb/README.md`](../../pcb/README.md).

**Mit dem XIAO** kein Modul: Das Board hat seinen eigenen Lader. Der Akku
wird an die Lötflächen `BAT+` und `BAT-` unter dem Board gelötet und lädt über
die USB-C-Buchse des Boards, langsam (etwa 100 mA: rund zwanzig Stunden für
2000 mAh, ein Akku von 500 bis 1000 mAh reicht). Aber mit Akku liefert das
XIAO keine 5 V mehr: Das Licht braucht seinen eigenen 5-V-Wandler zwischen
`BAT+` und dem `+` des Streifens (vorher eingestellt, wie oben). Für den
Ladestand ist der Teiler weiterhin nötig, an GPIO9 (D10); mit der
Speicherkarte ist dieser Pin belegt: mit `battery_pin` einen anderen angeben.

Ohne Teiler bedeutet der angezeigte Ladestand nichts, aber der Schlaf
funktioniert.

**CAD**: `deck_battery` = 1 (Standard) ergibt den Akkuhalter, die Tasche der
Ladeplatine (`chg_board_l`, `chg_board_w`) und die Aussparung ihrer Buchse
hinten im Deck; 2 ergibt nur den Halter, für das XIAO; 0 nichts. Der Halter
(`11`) wird auf den Deckel geklebt, in seinen gravierten Umriss. Die
Ladeplatine wird hinter den Akku geschoben, Buchse nach hinten; die Drähte
des Akkus laufen durch die Lücke der Wand zwischen beiden, die Drähte zum
Board über die rechte Wand der Tasche, die dort niedriger ist. Der Wandler
wird daneben mit doppelseitigem Klebeband befestigt. Es gibt keinen
Hauptschalter.

### 3.6 Ton: Piepen oder Stimme

- **Passiver Summer** (Piezo ohne Oszillator), Paket `buzzer`: Er piept am
  Ende eines Timers, für die Erinnerungen und bei jedem Ergebnis. GPIO3 beim
  Freenove, GPIO43 (D6) beim XIAO.
- **Lautsprecher**, Paket `speaker`, statt des Summers: ein I2S-Verstärker
  MAX98357A und ein kleiner Lautsprecher (4 oder 8 Ohm, 28 mm). Das Gerät wird
  zu einem Mediaplayer von Home Assistant, der es „Iod ist bereit für die
  Messung" sagen lassen kann (§7).
- **Stimme ohne Home Assistant**, Pakete `voice-fr` und `voice-en`: derselbe
  Lautsprecher, mit Sätzen, die in der Firmware abgelegt sind.

Summer oder Lautsprecher: das eine oder das andere. Beim Freenove nutzt der
Verstärker die Pins des Speicherkartensteckplatzes: Lautsprecher **oder**
Karte.

**CAD**: `deck_sound` = 1 (12-mm-Summer) oder 2 (28-mm-Lautsprecher): ein Ring
unter der Oberseite des Decks, hinter Löchern.

### 3.7 Status-LED

Eine adressierbare RGB-LED zeigt den Zustand von Weitem (die Farben stehen in
§6), Paket `led-rgb`. Das Freenove hat eine auf dem Board (GPIO48), aber sie
ist unter dem Deck verborgen: Um sie zu sehen, eine im Loch der Blende
verdrahten. Beim XIAO: GPIO44 (D7).

Das Loch der Blende ist 5,2 mm weit (`led_d`): Es ist für eine adressierbare
**bedrahtete 5-mm-LED** (PL9823, APA106) gemacht, von unten eingesteckt. Ein
WS2812B-Pixel auf seiner kleinen runden Platine (etwa 10 mm), unter das Loch
geklebt, geht auch. Ein Stick mit 8 LEDs (51 x 10 mm) ist für die
Standardblende zu lang: Zwischen Display und dritter Taste bleiben 22 mm.

**Verdrahtung**: 5 V, GND und der Dateneingang (DIN) an den Pin.

**Farbreihenfolge**: `rgb_led_order: RGB` für eine bedrahtete 5-mm-LED; `GRB`,
der Standard, für eine WS2812. Mit der falschen Reihenfolge sind Rot und Grün
vertauscht: Ein Ergebnis `ok` würde rot leuchten.

**CAD**: `deck_leds` = 0, 1 oder 3 Löcher.

### 3.8 Speicherkarte

Mit einer microSD-Karte (FAT32) bewahrt das Gerät die Fotos jeder
Kalibrierung und die letzten Messungen jedes Tests auf (§6). Beim Freenove
kommt sie in den Steckplatz des Boards (Paket `sd-card-freenove`); beim XIAO
in den Steckplatz der Sense-Erweiterungsplatine (Paket `sd-card-xiao`).

### 3.9 Pins, und was nicht zusammengeht

Standard-Pins; jeder lässt sich mit einer Substitution ändern (`light_pin`,
`button_a_pin`, `sled_pin`, `battery_pin`…), siehe §4.

| Funktion | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Licht | GPIO14 | GPIO1 (D0) |
| Display SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Taste A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Drehknopf A / B (sein Taster ist Taste A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Schubladenschalter | GPIO42 (der Pin von Taste C) | GPIO4 (der Pin von Taste C) |
| Summer | GPIO3 | GPIO43 (D6) |
| RGB-LED | GPIO48 (auf dem Board) | GPIO44 (D7) |
| Akkumessung | GPIO2 | GPIO9 (D10) |
| I2S-Verstärker LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Speicherkarte | Steckplatz des Boards: GPIO38 / 39 / 40 | Erweiterungsplatine: GPIO7 / 8 / 9 / 21 |

Was nicht zusammengeht:

- Schubladenschalter und eine dritte Taste (derselbe Pin), außer der Schalter
  bekommt einen anderen Pin;
- Schubladenschalter und Drehknopf: Der Kontakt B des Drehknopfs liegt auf
  demselben Pin. Dem Schubladenschalter mit `sled_pin` einen anderen geben,
  zum Beispiel den Pin der Akkumessung, wenn der Ladestand nicht gemessen wird
  (GPIO2 beim Freenove; GPIO9 beim XIAO, den auch die Speicherkarte belegt);
- Summer und Lautsprecher;
- beim Freenove Lautsprecher und Speicherkarte (dieselben Pins);
- beim XIAO belegt die Speicherkarte D8 bis D10: kein Lautsprecher und keine
  Akkumessung auf diesen Pins.

ESPHome warnt, dass GPIO3 (der Summer des Freenove) ein Strapping-Pin ist:
harmlos für einen Ausgang, der im Ruhezustand low ist.

### 3.10 Teileliste, mit Bezugsangaben

Für die Hauptplatine (`deck_power` = 2) gilt eine eigene Liste: [**Stückliste**](parts.de.md).

Bezugsangaben vom Dezember 2026. Markenlose Teile (Displays, Lademodule,
Streifen) ändern sich von Verkäufer zu Verkäufer: Ihre Maße vor dem Druck
prüfen. Noch keines wurde mit dem Gerät ausprobiert.

**Minimalaufbau**

| Teil | Bezug | Anz. | Hinweise |
|---|---|---|---|
| Kamera-Board | Freenove ESP32-S3-WROOM CAM, Art. **FNK0085**; oder Seeed Studio XIAO ESP32S3 Sense, Art. **113991115** | 1 | Die 16-MB-Variante des Freenove (FNK0085B) geht auch. Das XIAO Sense kommt mit Kamera und microSD-Platine; sein Sensor ist je nach Charge ein OV2640 oder ein OV3660 |
| LED-Streifen | weißer **5-V**-COB-Streifen („FCOB"), 320 LEDs/m, CRI 90 oder mehr, 4000 K, 8 mm breit; zum Beispiel SuperLightingLED FSLDRCOB-5V | 20 cm | vier Stücke von 5 cm |
| MOSFET | **IRLZ44N** (Gehäuse TO-220); oder ein anschlussfertiges Modul „Dual AOD4184" (34 x 17 mm), mit 3,3 V geschaltet | 1 | kein IRF520-Modul |
| Widerstände | 220 Ω und 10 kΩ, 1/4 W | 1 + 1 | mit dem IRLZ44N |
| Graue Referenzfelder | neutraler Graukarton 18 % (Graukarte für Fotografen) | 2 Quadrate von 20 mm | |
| Filament | matt schwarz für Haube, Schublade und Hut; matt weiß für die Platten; natur oder weiß für den 0,8-mm-Diffusor | | PLA oder PETG |
| Versorgung | 5-V-USB-Ladegerät, 1 A oder mehr, und sein USB-C-Kabel | 1 | |
| Board-Halter | selbstschneidende Schrauben M3 x 8; 1,75-mm-Filament | 2 Schrauben, 2 Stücke von 6 mm | die Klemme des Freenove-Boards; die Passstifte des Halters |

**Optionen**

| Option | Teil | Bezug | Anz. |
|---|---|---|---|
| Schubladenschalter | Reedkontakt | **MKA-14103**, Klasse 10-15 AT; oder Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | Magnet | Neodym N35, Scheibe 10 x 2 mm | 1 |
| Oberes Deck | Schrauben der Blende | M3 x 8 selbstschneidend | 4 |
| Display | I2C-OLED-Modul mit 4 Pins | 0,96" SSD1306 128x64; oder 0,91" SSD1306 128x32; oder 1,3" SH1106 128x64 | 1 |
| Tasten | Tastaturschalter | Cherry MX oder kompatibel (Gateron, Kailh), Plattenmontage, mit Tastenkappen | 1 bis 3 |
| | oder runde Taster | **PBS-33B** (12-mm-Loch) | 1 bis 3 |
| | oder Drehknopf | Drehgeber EC11 oder Modul KY-040 (mit seiner Mutter an der Blende, `deck_button_type` = 3) | 1 |
| Akku | Akku | LiPo **103450**, 3,7 V, 2000 mAh, mit Schutzschaltung; zum Beispiel Jauch LP103450JH+PCM+PTC | 1 |
| | Lader (Freenove) | **TP4056-USB-C-Modul mit Schutzschaltung** (Chips TC4056A und DW01A), 28 x 17,5 mm: seine Buchse ist der Anschluss des Geräts | 1 |
| | 5-V-Wandler | **MT3608**-Modul mit USB-C-Eingang, 30 x 17,5 mm (einzustellen), oder fester 5-V-Aufwärtswandler mit 1 A oder mehr | 1 |
| | Einbaubuchse | **einrastende USB-C-Buchse, 2 Drähte** (Loch 13,5 x 5,45 mm, Flansch 17,7 x 9,4 mm) (nur mit `usbc_panel` = 1) | 1 |
| | statt des MOSFET | **5-V-Relaisplatine, 1 Kanal**, mit einem Loch in jeder Ecke (Relais JQC3F-05VDC-C, Stifte S + -); oder die schmale mit Optokoppler (SRD-05VDC-SL-C, 35,2 x 16,2 mm, Stifte V G T, `relay_holes` = 2) | 1 |
| | Teiler | Widerstände 100 kΩ | 2 |
| Ton | Summer | TDK **PS1240P02BT**: passiver Piezo 12,2 x 6,5 mm, direkt an den Pin | 1 |
| | oder „12085"-Summer | passiver magnetischer Summer 12 x 8,5 mm, mit Transistor S8050 oder 2N2222, 1 kΩ und Diode 1N4148 | 1 |
| | oder Verstärker und Lautsprecher | I2S-Verstärker **MAX98357A** (Adafruit 3006) und Lautsprecher 28 mm, 8 Ω, 2 W | 1 + 1 |
| Status-LED | adressierbare 5-mm-LED | **PL9823-F5** oder **APA106-F5** (mit `rgb_led_order: RGB`) | 1 |
| Speicherkarte | microSD | höchstens 32 GB, in FAT32 formatiert | 1 |

Zwei Fallen: Passive elektromagnetische Summer mit 16 Ω (oft „12085"
beschriftet) ziehen zu viel für einen Pin, sie brauchen einen Transistor; und
ein Akku ohne Schutzschaltung darf nicht verwendet werden.

## 4. Die Firmware installieren

**Fertiges Image.** Die Releases enthalten vier Images (`freenove-oled096`,
`freenove-oled091`, `xiao-oled096`, `xiao-oled091`), jedes mit Display, drei
Tasten und Summer (beim Freenove dazu Status-LED und Speicherkarte). Was nicht
verdrahtet ist, wird ignoriert.

1. Das Board per USB anschließen, <https://web.esphome.io> öffnen (Chrome oder
   Edge), *Connect*, *Install*, `reef-colorimeter-<image>.factory.bin` wählen.
2. Ihm auf dieser Seite das eigene WLAN geben, oder überspringen: Das Gerät
   öffnet dann seinen Hotspot `reef-colorimeter-xxxxxx`, und seine Seite ist
   unter <http://192.168.4.1>.
3. Home Assistant findet es; das ESPHome-Dashboard bietet an, es zu
   *übernehmen* (adopt), und schreibt das YAML unten.

**Eigenes YAML.** [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
kopieren und die Zeilen dessen behalten, was verdrahtet ist. Die Pakete der
Optionen sind in §3 beschrieben. Jedes ist eine kurze kommentierte Datei in
`esphome/packages/`: eine öffnen, um zu sehen, was die Option tut, und um sie
zu ändern (Melodien, Druckdauern, LED-Farben…).

## 5. Ersteinrichtung

Die Seite des Geräts öffnen: `http://<seine Adresse>/`.

**Station** (einmal). Die weiße Küvettenplatte in die Kammer stellen. Ein Foto
machen, dann darauf den Kreis der Küvette, die weiße Zone und die
Referenzfelder (die grauen Felder) platzieren. Die Belichtungstaste sucht die
Kameraeinstellung, die die weiße Zone auf den richtigen Wert bringt, und
sperrt sie für alle späteren Bilder. Speichern.
*Clear the exposure* verwirft sie, um neu zu beginnen.

**Kalibrierung** (einmal pro Test; wieder etwa einmal im Jahr oder wenn sich
das Licht geändert hat). Den Test wählen, die Kalibrierplatte mit der Karte
des Tests einschieben und fotografieren; den Rahmen auf die Karte setzen (die
Farbfelder werden nach dem Katalog platziert, bei Bedarf nachjustieren) und die
Farben lesen; die **leere** Küvettenplatte wieder einsetzen und fotografieren.
Optional: Küvetten mit bekanntem Wert ersetzen die gedruckte Karte.

**Einstellungen.** Das reeftank-Aquarium, das automatische Senden, die
Reaktionszeiten, Erinnerungen, Töne. Die Tasten und das kleine Display sind
dort nachgebildet, um sie vor dem Verdrahten auszuprobieren.

## 6. Täglicher Gebrauch

### Reaktions-Timer

Jeder Test hat seine Wartezeit zwischen dem letzten Reagenz und der Ablesung
(aus dem Katalog; eigene in *Einstellungen* eintragen). Den Timer eines Tests
starten, wenn sein letztes Reagenz zugegeben wird. Mehrere laufen gleichzeitig:

> Ich bereite Iod vor (20 min) und starte seinen Timer. Eine Minute später
> bereite ich Nitrat vor (9 min) und starte seinen Timer. Nach 10 min piept das
> Gerät: **NO3 bereit**. Es kommt zuerst in die Kammer. Nach 20 min: **I bereit**.

Ist eine Reaktion abgeschlossen, piept das Gerät, die LED pulsiert gelb, das
Display und die Karte zeigen den Test und wählen ihn aus. Bleibt er ungelesen,
erinnert es jede Minute daran (standardmäßig fünfmal).

![Timer](../img/page-timers.png)

### Messung und Erkennung des Tests

Den Test wählen oder **AUTO** lassen: Die Küvette wird mit jeder kalibrierten
Farbskala gelesen, und das Gerät behält die Tests, zu denen ihre Farbe passt.

- Ein möglicher Test (das Orange von Iod): dieser.
- Mehrere Tests desselben Farbtons (ein helles Violett ist Nitrit **oder**
  Nitrat): Wartete nur die Küvette eines von ihnen auf ihren Timer, ist es
  dieser. Sonst **fragt** das Gerät: Es listet die möglichen Tests mit dem Wert
  auf, den jeder ergeben würde.
- Keine Farbskala passt: Die nächstliegende wird als Fehler gemeldet, und es
  wird nichts gesendet.

Jedes Ergebnis ist `ok`, `warning` oder `error`; standardmäßig wird nur `ok`
gesendet.

### Drei Sicherungen

- **Leere Kammer.** Bei jeder Kalibrierung merkt sich das Gerät, wie die
  Platte ohne Küvette aussieht. Eine Messung, die dasselbe findet, antwortet
  „keine Küvette" statt eines Werts (Einstellung *Leere Kammer*, 0 schaltet
  sie ab).
- **Reaktion abgeschlossen?** Mit *Erneut lesen nach* (zum Beispiel 30 s) wird
  die Farbe ein zweites Mal gelesen: Der Wert ist die zweite Lesung, und eine
  Farbe, die sich dazwischen verändert hat, macht das Ergebnis zu einem
  `warning` („die Farbe ändert sich noch"), das nicht gesendet wird.
  Standardmäßig aus: Es verlängert die Messung entsprechend.
- **Schubladenschalter** (Option aus §3.1). Keine Messung bei offener
  Schublade. Schließt sie sich über einer Küvette, die auf ihren Timer
  wartete, startet die Messung von selbst (*Beim Schließen der Schublade
  messen*: nie, wenn eine Küvette fertig ist, jedes Mal).

### Speicherkarte

Mit einer microSD-Karte (Option aus §3.8) bewahrt das Gerät darauf die Fotos
**jeder Kalibrierung** (die Karte des Tests, die leere Platte) mit ihrer Datei
auf, und die **letzten Messungen jedes Tests** (standardmäßig 20) mit ihrem
Foto und allen Details der Lesung. Anzusehen im Reiter *Debug* der Seite, oder
die Karte an einem Computer lesen (`reef-colorimeter/measurements/<test>/`,
`.../calibrations/<test>/`). Ohne Karte ändert sich nichts: Der Flash behält,
was das Gerät braucht, und die letzten 10 Messungen aller Tests.

### Display und Tasten

| | 1 Taste | 2 Tasten | 3 Tasten | Drehknopf |
|---|---|---|---|---|
| Nächster Test | kurzer Druck | A kurz | A kurz | drehen |
| Vorheriger Test | | | A lang | drehen |
| Messen / bestätigen | langer Druck (0,7 s) | B kurz | B kurz | drücken |
| Timer des angezeigten Tests starten / stoppen | Doppeldruck | B lang | C | langer Druck |
| Zurück (Frage verwerfen, fertige Küvette verwerfen, zurück zu AUTO) | 3 s | A lang | B lang | 3 s |

**Nach einem Ergebnis**, sobald Home Assistant geantwortet hat (eine oder zwei
Sekunden, siehe
[Werte speichern, assistierte Dosierung](#werte-speichern-assistierte-dosierung)),
fügt das Display die Tendenz gegenüber dem Wert davor hinzu: `ppb -10 (60)`
heißt „10 weniger als die 60 vom letzten Mal". Schlägt eine Dosierpumpe eine
andere Dosis vor, zeigt die untere Zeile `OK: dose 2.1>2.5`. **OK** öffnet
dann die Frage (die Pumpe, die Dosis, die sie nehmen würde); **nochmals OK
wendet sie an**. Jede andere Taste, oder zwei Minuten ohne Antwort, lässt die
Pumpe, wie sie ist: Der Vorschlag bleibt in Home Assistant ausstehend. Gibt es
nichts zu beantworten (`dose 2.1 confirmed`, `suspect: test again` oder keine
Pumpe für diesen Parameter), quittiert jede Taste das Ergebnis wie bisher.

Status-LED: aus, nichts zu tun; blau, Messung läuft; gelb pulsierend, eine
Küvette ist fertig; violett pulsierend, eine Frage: welcher Test? oder diese
Dosis anwenden?; grün, orange, rot: Ergebnis `ok`, `warning`, `error`.

![Abfolge der Anzeigen](../img/screen-flow.svg)

*Abfolge der Anzeigen (mit dem Drehknopf; für Tasten siehe die Tabelle oben).*

### Das Menü

Die Liste der Tests endet mit **MENU**; **OK** öffnet es. Im Menü:

| | 1 Taste | 2 Tasten | 3 Tasten | Drehknopf |
|---|---|---|---|---|
| Nächste / vorige Zeile | kurz | A kurz | A kurz / A lang | drehen |
| Öffnen, ausführen | lang (0,7 s) | B kurz | B kurz | drücken |
| Eine Ebene zurück | doppelt | B lang | C | lang drücken |
| Menü verlassen | 3 s | A lang | B lang | 3 s |

Es schließt sich nach einer Minute ohne Taste von selbst.

Mit dem Drehknopf enden die Listen an der ersten und letzten Zeile; mit Tasten
beginnen sie von vorn.

![Übersicht des Menüs](../img/menu-map.svg)

*Die Seiten des Menüs. Grün: führt aus und verlässt das Menü. Orange: führt aus und bleibt. Grau: nur Anzeige. `*`: mit dem Paket `sleep` oder `battery`. `< Back` geht eine Ebene zurück.*

![Seiten des Menüs](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, dann die Tests (ab 6 nach Marke gruppiert)
├─ Timers         laufende (OK = abbrechen), Start... zum Starten
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  Alter der Kalibrierung, ! nach einem Jahr
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       Version, Restart
└─ Power off      Tiefschlaf, nach Bestätigung (sleep / battery)
```

*My tests* nimmt einen Test aus den Tasten und dem Menü, ohne seine
Kalibrierung anzurühren; auf der Seite geht das auch (*Settings*, Spalte
*On the device*). *Results > Send waiting* schickt sofort die Werte, die auf
Home Assistant warten, *Dose to confirm* öffnet die Frage der Pumpe erneut.
Eine Kalibrierung setzt die Farbfelder auf einem Foto: Das Menü nennt nur die
Adresse der Seite. *Sleep after* und *Power off* gibt es nur mit dem Paket
`sleep` oder `battery`. Die Texte des Displays sind englisch.

## 7. Home Assistant

**Entitäten**: letzter Wert, letztes Ergebnis, Status, Reaktions-Timer,
wartende Werte, Taste *Messen*, Kamera der Kammer, Licht der Kammer (dazu LED,
Akku, Stimme, Firmware-Update mit ihren Optionen).

Mit dem Paket `sleep` oder `battery` versetzt die Taste *Power off* das Gerät
sofort und ohne Rückfrage in den Tiefschlaf: laufende Timer gehen verloren.
Während einer Messung bewirkt sie nichts. Im Schlaf ist das Gerät nicht im
Netzwerk: nur Taste A (der Druck auf den Drehknopf) weckt es, nicht Home
Assistant.

Zwei Einstellungen des Pakets `sleep` sind auch da: *Automatic sleep* (aus: das
Gerät schläft nur auf Anforderung) und *Sleep after*, 1 bis 120 Minuten ohne
Aktivität. Sie folgen dem Menü und der Seite.

Der Sensor *Status* wechselt kurz vor dem Tiefschlaf auf `sleeping` und behält
diesen Wert bis zum Aufwachen; verschwindet das Gerät, ohne zu schlafen (kein
Strom), wird es *nicht verfügbar*.

**Aktionen** (`esphome.<name>_...`): `measure` (test: eine ID, `auto` oder
leer für den gewählten Test), `timer_start` (test, seconds: 0 = die Zeit des
Tests), `timer_cancel`, `choose`, `discard`, `send_waiting`, `power_off`, `dose_answer`
(advice: die ID einer vorgeschlagenen Dosis, wie `get_state` sie liefert;
apply: true, um sie an der Pumpe einzustellen, false, um sie ausstehen zu
lassen), `get_state`.

**Ereignisse**: `esphome.reef_colorimeter_measurement` (test, parameter,
value, unit, status, time) und `esphome.reef_colorimeter_timer` (event:
started / finished / reminder, test, label, name).

### Lovelace-Karte

![Karte](../img/card-timers.png)

Dieser Knopf öffnet die Karte im **Marketplace** Ihres Home Assistant; dann
*Installieren* und die Seite neu laden:

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Vor Home Assistant 2026.11 öffnet derselbe Knopf HACS. Die Karte ist ein
benutzerdefiniertes Repository: Der Marketplace braucht ein verknüpftes
GitHub-Konto.

Von Hand: `dist/reef-colorimeter-card.js` nach `config/www/` kopieren,
`/local/reef-colorimeter-card.js` als Dashboard-Ressource (JavaScript-Modul)
hinzufügen.

Die Karte findet die Kolorimeter in Home Assistant selbst: Name, Seite und
Status-Sensor. Bei mehreren zeigt sie eine Liste; um sie auf eines festzulegen,
wählen Sie es im Editor der Karte oder in YAML:

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # optional
```

Sie zeigt die Timer, startet die Messung, fragt nach, wenn zwei Tests dieselbe
Farbe haben, und zeigt das letzte Ergebnis mit seiner Tendenz und der Dosis,
die eine Pumpe daraus vorschlägt (*Anwenden* / *Nicht jetzt*, siehe unten).

Der Knopf ⏻ oben versetzt das Gerät nach Rückfrage in den Tiefschlaf (Paket
`sleep` oder `battery`).

**Station und Kalibrierung über die Karte.** Der Knopf ◎ öffnet diese beiden
Ansichten der Seite in einem Fenster. Sie laufen über Home Assistant: Das
funktioniert mit HTTPS und von unterwegs, ohne das Passwort der Seite.

![Die vorgeschlagene Dosis, auf der Karte](../img/card-dose.png)

### Werte speichern, assistierte Dosierung

Jeder Wert wird mit `reeftank.water_test` gespeichert (Aquarium, Parameter,
Wert, Datum der Messung): das Aquarium im YAML (`aquarium:`) oder in den
*Einstellungen* festlegen. Der Chemie-Sensor von reeftank ist die Stelle, an
der andere Integrationen den letzten Test lesen.

**Die Antwort kommt zum Gerät zurück.** Im selben Aufruf sagt reeftank, wie
sich der Wert zum vorigen verhält, und fragt die Dosierpumpen dieses Aquariums,
was sie daraus machen: Ein ReefDose-Kopf (Integration redsea) oder ein
Reefdoser-EVO-Kanal (Integration aquamedic), oder ein Chihiros-Kopf (Integration reeftank), in **assistierter Dosierung** für
diesen Parameter berechnet seine Dosis mit dem neuen Wert neu. Display, Seite
und Lovelace-Karte zeigen dann:

- die **Tendenz**: um wie viel sich der Wert verändert hat, nach oben oder
  unten, und ausgehend von welchem Wert (mit dessen Datum auf der Seite);
- für jede Pumpe ihre **aktuelle Dosis und die vorgeschlagene** (zum Beispiel
  2,1 → 2,5 mL pro Tag), mit einem Hinweis, wenn die Änderung durch die eigene
  Grenze der Pumpe gedeckelt wurde (standardmäßig 20 %);
- oder **Dosis bestätigt**, wenn die aktuelle Dosis die richtige ist, oder
  **erneut testen**, wenn der Wert nicht zu dem passt, was der Verlauf der
  Pumpe erwarten lässt: Auf einen zweifelhaften Wert wird keine Dosis
  vorgeschlagen.

![Die vorgeschlagene Dosis, auf der Seite](../img/page-dose.png)

**Ja oder nein.** An einer Pumpe wird ohne Ihre Antwort nichts geändert:

- **ja** (*Anwenden* auf der Seite oder der Karte, zweimal OK am Gerät): Die
  Dosis wird über `reeftank.dose_apply` an der Pumpe eingestellt, und das
  Gerät meldet, ob die Pumpe sie übernommen hat;
- **nein** (*Nicht jetzt*, jede andere Taste oder keine Antwort): Es wird
  nichts gesendet. Der Vorschlag bleibt in Home Assistant ausstehend, wo die
  eigene Taste der Pumpe *Vorgeschlagene Dosis anwenden* weiterhin
  funktioniert, und *Doch anwenden* bleibt auf der Seite und der Karte bis zur
  nächsten Messung dieses Parameters.

Ein Vorschlag, der nicht mehr aktuell ist (ein neuerer Test wurde inzwischen
gespeichert, eine andere Dosis an der Pumpe eingestellt), wird beim Annehmen
abgelehnt: Es wird nichts angewendet, und das Gerät meldet es. Erneut messen
oder die Pumpe in Home Assistant ansehen.

Was es braucht: die Integrationen reeftank, redsea und aquamedic in einer
Version mit der Dosisempfehlung (`reeftank.dose_advice` in *Entwicklerwerkzeuge
> Aktionen*); die Pumpe im reeftank-Aquarium platziert, in *assistierter
Dosierung* für den Parameter, mit bekannter Wirkstärke und bekanntem
Wasservolumen; und, wie beim Speichern der Werte, das Gerät mit der Erlaubnis,
Home-Assistant-Aktionen auszuführen (eine Option des Geräts in der
ESPHome-Integration). Mit einem älteren reeftank wird der Wert weiterhin
gespeichert, ohne Tendenz von Home Assistant und ohne Dosis.

Ohne Home Assistant vergleicht das Gerät mit dem letzten Wert, den es selbst
für diesen Parameter behalten hat (die Seite sagt es); die Werte warten und
werden bei der Wiederverbindung gesendet, und die Dosis wird dann für den
letzten erfragt.

Für jedes andere Ziel ruft eine Automatisierung auf das Ereignis
`esphome.reef_colorimeter_measurement` die gewünschte Aktion auf (zum Beispiel
`redsea.record_measurement`). Im YAML meldet der Trigger `on_dose` der
Komponente, was eine Pumpe geantwortet hat und was aus einem Vorschlag
geworden ist (ein Piepen, ein gesprochener Satz: siehe `esphome/README.md`).

### Stimme

Mit dem Paket `speaker` ist das Gerät ein Mediaplayer von Home Assistant. Der
Blueprint `homeassistant/reef_colorimeter_voice.yaml` sagt am Ende jedes Timers
den Satz Ihrer Wahl („Iod ist bereit für die Messung"), mit jeder
Sprachausgabe, auf jedem Lautsprecher: dem des Geräts oder einem smarten
Lautsprecher im Raum, wenn das Gerät nur einen Summer hat.

Ohne Home Assistant tun die Pakete `voice-fr` und `voice-en` dasselbe mit
Sätzen, die in der Firmware abgelegt sind („Nitrate is ready for the
measurement"), einer pro üblichem Parameter. Die Stimme ist ein freier
Synthesizer, eher mechanisch: `tools/make_voice.py` erzeugt sie neu, und die
Dateien in `esphome/voice/` lassen sich durch eigene ersetzen.

### MQTT

Das Paket `mqtt` veröffentlicht zusätzlich Ergebnisse (`<name>/measurement`)
und Timer (`<name>/timer`).

## 8. Bekannte Grenzen

- Nie an Hardware ausprobiert: Die Farbreihenfolge des JPEG-Decoders (*Rot und
  Blau tauschen* in den Einstellungen, wenn die gelesenen Farben falsch sind),
  die gesperrte Belichtung, die Tastenzeiten, der Ton und der I2S-Verstärker
  sind zu bestätigen. Das Paket `speaker` und die anderen Optionen von
  `test-all-options` wurden von ESPHome geprüft, nicht kompiliert.
- Farbflächen und Reaktionszeiten des Katalogs (Iod 20 min, Nitrat 9 min) sind
  als „nicht überprüft" markiert; Nitrit hat keine Zeit im Katalog: die eigene
  eintragen.
- Die Schwelle der leeren Kammer, die Speicherkarte, der Schubladenschalter und
  die aufgenommene Stimme haben ebenfalls noch keine Hardware gesehen.
- Die Taschen von Reedkontakt, Magnet und Ladeplatine sind nach den üblichen
  Maßen dieser Teile gezeichnet, ohne sie in der Hand zu haben: die eigenen vor
  dem Druck messen.
- Der Board-Halter folgt den an einem Freenove-Board gemessenen Maßen; die der
  Kamera (Höhe ihres quadratischen Sockels, Durchmesser ihres runden Teils)
  wurden von Fotos abgelesen. Er ist noch nicht gedruckt: nach einem ersten
  Versuch mit Anpassungen rechnen.
- Tendenz und vorgeschlagene Dosis: mit dem echten Code der drei Integrationen
  in einem Test-Home-Assistant geprüft (ein Wert gespeichert, ReefDose-Kopf und
  Reefdoser-Kanal antworten, die Dosis an einer simulierten Pumpe eingestellt)
  und mit dem simulierten Gerät für Seite und Karte; die Firmwareseite
  kompiliert, hat aber nie mit einem echten Home Assistant gesprochen, und noch
  nie wurde auf diese Weise eine Dosis an einer echten Pumpe eingestellt. Die
  ersten an der Pumpe nachprüfen.
- Die Seite hat standardmäßig kein Passwort (`username` / `password` unter
  `reef_colorimeter:`). Jeder, der sie öffnen kann, kann eine vorgeschlagene
  Dosis annehmen.

## 9. Entwicklung

```
make -C test/host                    # colour reading, timers, buttons, simulated chamber
python3 tools/mock_device.py         # pretend device: the page on http://127.0.0.1:8765
python3 test/page/test_page.py       # the page in a browser (Playwright)
python3 test/page/test_card.py       # the Lovelace card, same
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # the assembly and use video (with Home Assistant and assisted dosing), one file per language (after freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
