<!-- made by pcb/parts_list.py: edit the texts there -->
# Płytka główna: lista elementów

Wszystko, co trzeba kupić do płytki głównej. **Oznaczenie** to nazwa nadrukowana na płytce obok miejsca elementu.

> Żadna płytka nie została jeszcze wykonana: przed zamówieniem położyć elementy na [planie 1:1](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), wydrukowanym w 100 %.

## Moduły

| Szt. | Element | Oznaczenie | Uwagi |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), z pinami | `CAMERA BOARD` | wpina się pod płytkę |
| **1** | **Ekran OLED 0,96"**, SSD1306, I2C, 24,7 x 27 mm | `SCREEN` | piny w kolejności GND VDD SCK SDA |
| **1** | **Ładowarka TP4056 USB-C, z zabezpieczeniem**, 17,5 x 28 mm | `TP4056` | musi mieć pola OUT i B |
| **1** | **Przetwornica MT3608, wersja USB-C**, 17,5 x 30 mm | `MT3608` | **przed wlutowaniem ustawić na 5,2 V** |
| **1** | **Akumulator LiPo 3,7 V, 2000 mAh** (103450) | `BATTERY` | **sprawdzić biegunowość wtyczki**: odwrócona niszczy ładowarkę |
| **1** | **Biała taśma LED, 5 V**, COB, CRI 90 lub więcej | `LED STRIP` | 20 cm: 4 kawałki po 5 cm, w kwadrat |

## Rezystory

Wszystkie 1/4 W, korpus 6,3 mm. Kierunek dowolny.

| Szt. | Element | Oznaczenie | Uwagi |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 i R15 tylko z D1 i D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Kondensatory

| Szt. | Element | Oznaczenie | Uwagi |
|:---:|---|---|---|
| **3** | **100 nF ceramiczny**, 16 V lub więcej, raster 5 mm | `C5` `C6` `C7` | C7 tylko z D9 |
| **1** | **100 µF elektrolityczny**, 10 V lub więcej, 6,3 x 11 mm | `C3` | + na kwadratowe pole |
| **1** | **220 µF elektrolityczny**, 10 V, 6,3 x 11 mm | `C4` | + na kwadratowe pole; wysokość najwyżej 11,5 mm |

## Diody i LED

| Szt. | Element | Oznaczenie | Uwagi |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | pasek po stronie K; D8 tylko z D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | pasek po stronie K |
| **1** | **LED czerwona**, 3 mm | `D1` | opcjonalnie: ładowanie |
| **1** | **LED zielona**, 3 mm | `D2` | opcjonalnie: naładowany |
| **1** | **LED RGB PL9823-F5**, 5 mm | `D9` | opcjonalnie: LED stanu |

## Tranzystory

| Szt. | Element | Oznaczenie | Uwagi |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**albo**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**albo**<br>`Q6` `Q7` | **jeden albo drugi, nigdy oba naraz.** NDP6020P: wierzch płytki, łatwy do lutowania, ale już nieprodukowany. AO3401A: spód płytki, maleńki, nadal produkowany |
| **1** | **IRLZ44N**, TO-220 | `Q3` | z literą L: nie IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | nie P2N2222A, ma odwrócone nóżki |

## Pokrętło, brzęczyk i złącza

| Szt. | Element | Oznaczenie | Uwagi |
|:---:|---|---|---|
| **1** | **Enkoder EC11** z przyciskiem, pionowy, oś 20 mm | `KNOB` |  |
| **1** | **Nasadka pokrętła**, wciskana na oś enkodera (6 mm) | `KNOB` | **często w zestawie z enkoderem**; ten sam kształt osi (D lub radełkowana), średnica najwyżej 16 mm |
| **1** | **Pasywny brzęczyk magnetyczny** 12 x 8,5 mm, 16 Ω | `BZ1` | rozstaw nóżek 7,6 mm (niektóre mają 6,5 mm) |
| **2** | **Złącze JST PH**, 2 piny, kątowe (S2B-PH-K) | `BATTERY` `LED STRIP` | akumulator i światło; do tego wtyczka z przewodami do taśmy |
| **1** | **Gniazdo 1 x 4**, 2,54 mm, wysokość 8,5 mm | `SCREEN` | do ekranu |
| **2** | **Gniazdo 1 x 20**, 2,54 mm, wysokość 8,5 mm | `CAMERA BOARD` | do płytki kamery, lutowane od **spodu** |
| **1** | **Listwa pinów**, 2,54 mm, 10 pinów | `TP4056` `MT3608` | pociąć na pojedyncze: 6 do ładowarki, 4 do przetwornicy |
| **1** | **Listwa 1 x 2** ze zworką | `ALWAYS ON` | opcjonalnie: „ALWAYS ON”, omija odcinanie zasilania |

## Śruby

| Szt. | Element | Oznaczenie | Uwagi |
|:---:|---|---|---|
| **12** | **Wkręt samogwintujący M3 x 8** |  | 6 do płytki, 4 do panelu, 2 do klamry |

## Gdzie są oznaczenia

![Gdzie są oznaczenia](../img/power-board-pcb.png)

Ta sama lista jako [arkusz](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (po angielsku).

Montaż oraz zamiennik NDP6020P: [`pcb/README.md`](../../pcb/README.md) (po angielsku).
