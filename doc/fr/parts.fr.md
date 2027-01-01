<!-- made by pcb/parts_list.py: edit the texts there -->
# Carte principale : liste des composants

Tout ce qu'il faut acheter pour la carte principale. Le **repère** est le nom imprimé sur la carte, à côté de l'emplacement du composant.

> Aucune carte n'a encore été fabriquée : posez vos composants sur le [plan à l'échelle 1:1](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), imprimé à 100 %, avant de commander.

## Modules

| Qté | Composant | Repère | À savoir |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), avec ses broches | `CAMERA BOARD` | s'enfiche sous la carte |
| **1** | **Écran OLED 0,96"**, SSD1306, I2C, 24,7 x 27 mm | `SCREEN` | broches dans l'ordre GND VDD SCK SDA |
| **1** | **Chargeur TP4056 USB-C, avec protection**, 17,5 x 28 mm | `TP4056` | doit avoir les pastilles OUT et B |
| **1** | **Élévateur MT3608, version USB-C**, 17,5 x 30 mm | `MT3608` | **à régler sur 5,2 V avant de le souder** |
| **1** | **Accu LiPo 3,7 V, 2000 mAh** (103450) | `BATTERY` | **vérifier la polarité de sa prise** : inversée, elle détruit le chargeur |
| **1** | **Ruban LED blanc, 5 V**, COB, CRI 90 ou plus | `LED STRIP` | 20 cm : 4 morceaux de 5 cm, en carré |

## Résistances

Toutes en 1/4 W, corps de 6,3 mm. Pas de sens de montage.

| Qté | Composant | Repère | À savoir |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 et R15 seulement avec D1 et D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Condensateurs

| Qté | Composant | Repère | À savoir |
|:---:|---|---|---|
| **3** | **100 nF céramique**, 16 V ou plus, pas de 5 mm | `C5` `C6` `C7` | C7 seulement avec D9 |
| **1** | **100 µF chimique**, 10 V ou plus, 6,3 x 11 mm | `C3` | + sur la pastille carrée |
| **1** | **220 µF chimique**, 10 V, 6,3 x 11 mm | `C4` | + sur la pastille carrée ; 11,5 mm de haut au plus |

## Diodes et LED

| Qté | Composant | Repère | À savoir |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | anneau du côté K ; D8 seulement avec D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | anneau du côté K |
| **1** | **LED rouge**, 3 mm | `D1` | facultatif : en charge |
| **1** | **LED verte**, 3 mm | `D2` | facultatif : charge finie |
| **1** | **LED RVB PL9823-F5**, 5 mm | `D9` | facultatif : LED d'état |

## Transistors

| Qté | Composant | Repère | À savoir |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**ou**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**ou**<br>`Q6` `Q7` | **l'un ou l'autre, jamais les deux.** NDP6020P : dessus, facile à souder, mais plus fabriqué. AO3401A : dessous, minuscule, encore fabriqué |
| **1** | **IRLZ44N**, TO-220 | `Q3` | avec un L : pas un IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | pas un P2N2222A, ses pattes sont inversées |

## Molette, buzzer et connecteurs

| Qté | Composant | Repère | À savoir |
|:---:|---|---|---|
| **1** | **Encodeur EC11** à poussoir, vertical, axe de 20 mm | `KNOB` |  |
| **1** | **Capuchon de molette**, à enfoncer sur l'axe de l'encodeur (6 mm) | `KNOB` | **souvent fourni avec l'encodeur** ; même forme d'axe (en D ou cranté), 16 mm de diamètre au plus |
| **1** | **Buzzer magnétique passif** 12 x 8,5 mm, 16 Ω | `BZ1` | pattes espacées de 7,6 mm (certains ont 6,5 mm) |
| **2** | **Connecteur JST PH**, 2 broches, coudé (S2B-PH-K) | `BATTERY` `LED STRIP` | accu et éclairage ; avec une prise câblée pour le ruban |
| **1** | **Barrette femelle 1 x 4**, 2,54 mm, haute de 8,5 mm | `SCREEN` | pour l'écran |
| **2** | **Barrette femelle 1 x 20**, 2,54 mm, haute de 8,5 mm | `CAMERA BOARD` | pour la carte caméra, soudées sur la face de **dessous** |
| **1** | **Barrette mâle**, 2,54 mm, 10 broches | `TP4056` `MT3608` | à couper une par une : 6 pour le chargeur, 4 pour l'élévateur |
| **1** | **Barrette mâle 1 x 2** et son cavalier | `ALWAYS ON` | facultatif : « ALWAYS ON », court-circuite la coupure d'alimentation |

## Visserie

| Qté | Composant | Repère | À savoir |
|:---:|---|---|---|
| **12** | **Vis M3 x 8 autotaraudeuse** |  | 6 pour la carte, 4 pour le panneau, 2 pour le pontet |

## Où sont les repères

![Où sont les repères](../img/power-board-pcb.png)

La même liste en [tableur](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (en anglais).

Montage, et par quoi remplacer le NDP6020P : [`pcb/README.md`](../../pcb/README.md) (en anglais).
