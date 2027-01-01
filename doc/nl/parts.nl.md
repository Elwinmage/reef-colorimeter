<!-- made by pcb/parts_list.py: edit the texts there -->
# Hoofdprint: onderdelenlijst

Alles wat u voor de hoofdprint moet kopen. Het **merkteken** is de naam die op de print staat, naast de plaats van het onderdeel.

> Er is nog geen print gemaakt: leg uw onderdelen op het [plan op schaal 1:1](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), afgedrukt op 100 %, voordat u bestelt.

## Modules

| Aantal | Onderdeel | Merkteken | Goed om te weten |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), met pinnen | `CAMERA BOARD` | wordt onder de print ingestoken |
| **1** | **OLED-scherm 0,96"**, SSD1306, I2C, 24,7 x 27 mm | `SCREEN` | pinnen in de volgorde GND VDD SCK SDA |
| **1** | **Lader TP4056 USB-C, met beveiliging**, 17,5 x 28 mm | `TP4056` | moet de soldeerpunten OUT en B hebben |
| **1** | **Omvormer MT3608, USB-C-versie**, 17,5 x 30 mm | `MT3608` | **op 5,2 V instellen voor het solderen** |
| **1** | **LiPo-accu 3,7 V, 2000 mAh** (103450) | `BATTERY` | **controleer de polariteit van de stekker**: omgekeerd vernielt hij de lader |
| **1** | **Witte ledstrip, 5 V**, COB, CRI 90 of meer | `LED STRIP` | 20 cm: 4 stukken van 5 cm, in een vierkant |

## Weerstanden

Allemaal 1/4 W, behuizing van 6,3 mm. Geen montagerichting.

| Aantal | Onderdeel | Merkteken | Goed om te weten |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 en R15 alleen met D1 en D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Condensatoren

| Aantal | Onderdeel | Merkteken | Goed om te weten |
|:---:|---|---|---|
| **3** | **100 nF keramisch**, 16 V of meer, steek 5 mm | `C5` `C6` `C7` | C7 alleen met D9 |
| **1** | **100 µF elektrolytisch**, 10 V of meer, 6,3 x 11 mm | `C3` | + op het vierkante soldeerpunt |
| **1** | **220 µF elektrolytisch**, 10 V, 6,3 x 11 mm | `C4` | + op het vierkante soldeerpunt; hoogstens 11,5 mm hoog |

## Diodes en leds

| Aantal | Onderdeel | Merkteken | Goed om te weten |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | ring aan de kant K; D8 alleen met D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | ring aan de kant K |
| **1** | **Rode led**, 3 mm | `D1` | optioneel: laadt |
| **1** | **Groene led**, 3 mm | `D2` | optioneel: geladen |
| **1** | **RGB-led PL9823-F5**, 5 mm | `D9` | optioneel: statusled |

## Transistors

| Aantal | Onderdeel | Merkteken | Goed om te weten |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**of**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**of**<br>`Q6` `Q7` | **het een of het ander, nooit beide.** NDP6020P: bovenkant, makkelijk te solderen, maar niet meer gemaakt. AO3401A: onderkant, piepklein, nog gemaakt |
| **1** | **IRLZ44N**, TO-220 | `Q3` | met een L: geen IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | geen P2N2222A, daarvan zijn de pootjes omgekeerd |

## Draaiknop, zoemer en connectoren

| Aantal | Onderdeel | Merkteken | Goed om te weten |
|:---:|---|---|---|
| **1** | **Encoder EC11** met drukknop, staand, as van 20 mm | `KNOB` |  |
| **1** | **Dop van de draaiknop**, wordt op de as van de encoder gedrukt (6 mm) | `KNOB` | **vaak bij de encoder geleverd**; zelfde asvorm (D of gekarteld), hoogstens 16 mm doorsnede |
| **1** | **Passieve magnetische zoemer** 12 x 8,5 mm, 16 Ω | `BZ1` | pootjes 7,6 mm uit elkaar (sommige hebben 6,5 mm) |
| **2** | **JST PH-connector**, 2 pinnen, haaks (S2B-PH-K) | `BATTERY` `LED STRIP` | accu en licht; met een stekker met draden voor de strip |
| **1** | **Vrouwelijke header 1 x 4**, 2,54 mm, 8,5 mm hoog | `SCREEN` | voor het scherm |
| **2** | **Vrouwelijke header 1 x 20**, 2,54 mm, 8,5 mm hoog | `CAMERA BOARD` | voor het camerabord, aan de **onderkant** gesoldeerd |
| **1** | **Mannelijke header**, 2,54 mm, 10 pinnen | `TP4056` `MT3608` | één voor één afknippen: 6 voor de lader, 4 voor de omvormer |
| **1** | **Mannelijke header 1 x 2** met jumper | `ALWAYS ON` | optioneel: "ALWAYS ON", overbrugt de uitschakeling |

## Schroeven

| Aantal | Onderdeel | Merkteken | Goed om te weten |
|:---:|---|---|---|
| **12** | **Zelftappende schroef M3 x 8** |  | 6 voor de print, 4 voor het paneel, 2 voor de klem |

## Waar de merktekens staan

![Waar de merktekens staan](../img/power-board-pcb.png)

Dezelfde lijst als [rekenblad](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (in het Engels).

Montage, en wat de NDP6020P vervangt: [`pcb/README.md`](../../pcb/README.md) (in het Engels).
