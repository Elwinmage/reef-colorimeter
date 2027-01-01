<!-- made by pcb/parts_list.py: edit the texts there -->
# Hauptplatine: Stückliste

Alles, was für die Hauptplatine zu kaufen ist. Die **Kennung** ist der Name, der auf der Platine neben dem Platz des Bauteils steht.

> Es wurde noch keine Platine hergestellt: Legen Sie Ihre Bauteile vor der Bestellung auf den [Plan 1:1](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), gedruckt mit 100 %.

## Module

| Anz. | Bauteil | Kennung | Hinweis |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), mit Stiftleisten | `CAMERA BOARD` | wird unter der Platine eingesteckt |
| **1** | **OLED-Display 0,96"**, SSD1306, I2C, 24,7 x 27 mm | `SCREEN` | Stifte in der Reihenfolge GND VDD SCK SDA |
| **1** | **Lader TP4056 USB-C, mit Schutzschaltung**, 17,5 x 28 mm | `TP4056` | muss die Lötpunkte OUT und B haben |
| **1** | **Aufwärtswandler MT3608, USB-C-Ausführung**, 17,5 x 30 mm | `MT3608` | **vor dem Einlöten auf 5,2 V einstellen** |
| **1** | **LiPo-Akku 3,7 V, 2000 mAh** (103450) | `BATTERY` | **Polung des Steckers prüfen**: verpolt zerstört er den Lader |
| **1** | **Weißer LED-Streifen, 5 V**, COB, CRI ab 90 | `LED STRIP` | 20 cm: 4 Stücke von 5 cm, im Quadrat |

## Widerstände

Alle 1/4 W, Körper 6,3 mm lang. Keine Einbaurichtung.

| Anz. | Bauteil | Kennung | Hinweis |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 und R15 nur mit D1 und D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Kondensatoren

| Anz. | Bauteil | Kennung | Hinweis |
|:---:|---|---|---|
| **3** | **100 nF Keramik**, ab 16 V, Raster 5 mm | `C5` `C6` `C7` | C7 nur mit D9 |
| **1** | **100 µF Elko**, ab 10 V, 6,3 x 11 mm | `C3` | + auf den eckigen Lötpunkt |
| **1** | **220 µF Elko**, 10 V, 6,3 x 11 mm | `C4` | + auf den eckigen Lötpunkt; höchstens 11,5 mm hoch |

## Dioden und LEDs

| Anz. | Bauteil | Kennung | Hinweis |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | Ring auf der Seite K; D8 nur mit D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | Ring auf der Seite K |
| **1** | **LED rot**, 3 mm | `D1` | optional: lädt |
| **1** | **LED grün**, 3 mm | `D2` | optional: geladen |
| **1** | **RGB-LED PL9823-F5**, 5 mm | `D9` | optional: Status-LED |

## Transistoren

| Anz. | Bauteil | Kennung | Hinweis |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**oder**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**oder**<br>`Q6` `Q7` | **entweder oder, nie beide.** NDP6020P: Oberseite, leicht zu löten, aber nicht mehr hergestellt. AO3401A: Unterseite, winzig, noch hergestellt |
| **1** | **IRLZ44N**, TO-220 | `Q3` | mit L: kein IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | kein P2N2222A, dessen Beine sind vertauscht |

## Drehknopf, Summer und Steckverbinder

| Anz. | Bauteil | Kennung | Hinweis |
|:---:|---|---|---|
| **1** | **Drehgeber EC11** mit Taster, stehend, Achse 20 mm | `KNOB` |  |
| **1** | **Drehknopf-Kappe**, wird auf die Achse des Drehgebers gesteckt (6 mm) | `KNOB` | **oft beim Drehgeber dabei**; gleiche Achsform (D oder gerändelt), höchstens 16 mm Durchmesser |
| **1** | **Passiver magnetischer Summer** 12 x 8,5 mm, 16 Ω | `BZ1` | Stiftabstand 7,6 mm (manche haben 6,5 mm) |
| **2** | **JST-PH-Buchse**, 2-polig, gewinkelt (S2B-PH-K) | `BATTERY` `LED STRIP` | Akku und Licht; dazu ein Stecker mit Kabel für den Streifen |
| **1** | **Buchsenleiste 1 x 4**, 2,54 mm, 8,5 mm hoch | `SCREEN` | für das Display |
| **2** | **Buchsenleiste 1 x 20**, 2,54 mm, 8,5 mm hoch | `CAMERA BOARD` | für das Kamera-Board, auf der **Unterseite** eingelötet |
| **1** | **Stiftleiste**, 2,54 mm, 10 Stifte | `TP4056` `MT3608` | einzeln abtrennen: 6 für den Lader, 4 für den Wandler |
| **1** | **Stiftleiste 1 x 2** mit Jumper | `ALWAYS ON` | optional: „ALWAYS ON“, überbrückt die Abschaltung |

## Schrauben

| Anz. | Bauteil | Kennung | Hinweis |
|:---:|---|---|---|
| **12** | **Selbstschneidende Schraube M3 x 8** |  | 6 für die Platine, 4 für die Blende, 2 für die Klemme |

## Wo die Kennungen stehen

![Wo die Kennungen stehen](../img/power-board-pcb.png)

Dieselbe Liste als [Tabelle](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (auf Englisch).

Zusammenbau und Ersatz für den NDP6020P: [`pcb/README.md`](../../pcb/README.md) (auf Englisch).
