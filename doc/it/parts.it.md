<!-- made by pcb/parts_list.py: edit the texts there -->
# Scheda principale: elenco dei componenti

Tutto ciò che serve acquistare per la scheda principale. La **sigla** è il nome stampato sulla scheda, accanto al posto del componente.

> Nessuna scheda è ancora stata prodotta: appoggiare i componenti sulla [pianta in scala 1:1](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), stampata al 100 %, prima di ordinare.

## Moduli

| Qtà | Componente | Sigla | Da sapere |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), con i suoi pin | `CAMERA BOARD` | si innesta sotto la scheda |
| **1** | **Schermo OLED 0,96"**, SSD1306, I2C, 24,7 x 27 mm | `SCREEN` | pin nell'ordine GND VDD SCK SDA |
| **1** | **Caricatore TP4056 USB-C, con protezione**, 17,5 x 28 mm | `TP4056` | deve avere le piazzole OUT e B |
| **1** | **Elevatore MT3608, versione USB-C**, 17,5 x 30 mm | `MT3608` | **regolarlo a 5,2 V prima di saldarlo** |
| **1** | **Batteria LiPo 3,7 V, 2000 mAh** (103450) | `BATTERY` | **controllare la polarità del connettore**: invertita, distrugge il caricatore |
| **1** | **Striscia LED bianca, 5 V**, COB, CRI 90 o più | `LED STRIP` | 20 cm: 4 pezzi da 5 cm, in quadrato |

## Resistenze

Tutte da 1/4 W, corpo di 6,3 mm. Nessun verso di montaggio.

| Qtà | Componente | Sigla | Da sapere |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 e R15 solo con D1 e D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Condensatori

| Qtà | Componente | Sigla | Da sapere |
|:---:|---|---|---|
| **3** | **100 nF ceramico**, 16 V o più, passo 5 mm | `C5` `C6` `C7` | C7 solo con D9 |
| **1** | **100 µF elettrolitico**, 10 V o più, 6,3 x 11 mm | `C3` | + sulla piazzola quadrata |
| **1** | **220 µF elettrolitico**, 10 V, 6,3 x 11 mm | `C4` | + sulla piazzola quadrata; alto al massimo 11,5 mm |

## Diodi e LED

| Qtà | Componente | Sigla | Da sapere |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | anello dal lato K; D8 solo con D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | anello dal lato K |
| **1** | **LED rosso**, 3 mm | `D1` | facoltativo: in carica |
| **1** | **LED verde**, 3 mm | `D2` | facoltativo: carica finita |
| **1** | **LED RGB PL9823-F5**, 5 mm | `D9` | facoltativo: LED di stato |

## Transistor

| Qtà | Componente | Sigla | Da sapere |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**oppure**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**oppure**<br>`Q6` `Q7` | **l'uno o l'altro, mai entrambi.** NDP6020P: lato superiore, facile da saldare, ma non più prodotto. AO3401A: lato inferiore, minuscolo, ancora prodotto |
| **1** | **IRLZ44N**, TO-220 | `Q3` | con la L: non un IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | non un P2N2222A, i cui piedini sono invertiti |

## Manopola, cicalino e connettori

| Qtà | Componente | Sigla | Da sapere |
|:---:|---|---|---|
| **1** | **Encoder EC11** con pulsante, verticale, albero da 20 mm | `KNOB` |  |
| **1** | **Cappuccio della manopola**, da infilare sull'albero dell'encoder (6 mm) | `KNOB` | **spesso fornito con l'encoder**; stessa forma dell'albero (a D o zigrinato), diametro massimo 16 mm |
| **1** | **Cicalino magnetico passivo** 12 x 8,5 mm, 16 Ω | `BZ1` | piedini a 7,6 mm (alcuni hanno 6,5 mm) |
| **2** | **Connettore JST PH**, 2 pin, ad angolo (S2B-PH-K) | `BATTERY` `LED STRIP` | batteria e luce; con una spina cablata per la striscia |
| **1** | **Strip femmina 1 x 4**, 2,54 mm, alta 8,5 mm | `SCREEN` | per lo schermo |
| **2** | **Strip femmina 1 x 20**, 2,54 mm, alta 8,5 mm | `CAMERA BOARD` | per la scheda della fotocamera, saldate sul lato **inferiore** |
| **1** | **Strip maschio**, 2,54 mm, 10 pin | `TP4056` `MT3608` | da tagliare uno a uno: 6 per il caricatore, 4 per l'elevatore |
| **1** | **Strip maschio 1 x 2** con ponticello | `ALWAYS ON` | facoltativo: «ALWAYS ON», esclude l'interruzione dell'alimentazione |

## Viti

| Qtà | Componente | Sigla | Da sapere |
|:---:|---|---|---|
| **12** | **Vite autofilettante M3 x 8** |  | 6 per la scheda, 4 per il pannello, 2 per il fermo |

## Dove si trovano le sigle

![Dove si trovano le sigle](../img/power-board-pcb.png)

Lo stesso elenco come [foglio di calcolo](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (in inglese).

Montaggio, e che cosa sostituisce l'NDP6020P: [`pcb/README.md`](../../pcb/README.md) (in inglese).
