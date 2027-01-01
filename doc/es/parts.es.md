<!-- made by pcb/parts_list.py: edit the texts there -->
# Placa principal: lista de componentes

Todo lo que hay que comprar para la placa principal. La **marca** es el nombre impreso en la placa, junto al lugar del componente.

> Todavía no se ha fabricado ninguna placa: coloque sus componentes sobre el [plano a escala 1:1](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), impreso al 100 %, antes de pedir.

## Módulos

| Cant. | Componente | Marca | A saber |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), con sus pines | `CAMERA BOARD` | se enchufa por debajo de la placa |
| **1** | **Pantalla OLED 0,96"**, SSD1306, I2C, 24,7 x 27 mm | `SCREEN` | pines en el orden GND VDD SCK SDA |
| **1** | **Cargador TP4056 USB-C, con protección**, 17,5 x 28 mm | `TP4056` | debe tener los puntos OUT y B |
| **1** | **Elevador MT3608, versión USB-C**, 17,5 x 30 mm | `MT3608` | **ajustarlo a 5,2 V antes de soldarlo** |
| **1** | **Batería LiPo 3,7 V, 2000 mAh** (103450) | `BATTERY` | **comprobar la polaridad de su conector**: invertida, destruye el cargador |
| **1** | **Tira LED blanca, 5 V**, COB, CRI 90 o más | `LED STRIP` | 20 cm: 4 trozos de 5 cm, en cuadrado |

## Resistencias

Todas de 1/4 W, cuerpo de 6,3 mm. Sin sentido de montaje.

| Cant. | Componente | Marca | A saber |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 y R15 solo con D1 y D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Condensadores

| Cant. | Componente | Marca | A saber |
|:---:|---|---|---|
| **3** | **100 nF cerámico**, 16 V o más, paso de 5 mm | `C5` `C6` `C7` | C7 solo con D9 |
| **1** | **100 µF electrolítico**, 10 V o más, 6,3 x 11 mm | `C3` | + en el punto cuadrado |
| **1** | **220 µF electrolítico**, 10 V, 6,3 x 11 mm | `C4` | + en el punto cuadrado; 11,5 mm de alto como máximo |

## Diodos y LED

| Cant. | Componente | Marca | A saber |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | anillo del lado K; D8 solo con D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | anillo del lado K |
| **1** | **LED roja**, 3 mm | `D1` | opcional: cargando |
| **1** | **LED verde**, 3 mm | `D2` | opcional: cargada |
| **1** | **LED RGB PL9823-F5**, 5 mm | `D9` | opcional: LED de estado |

## Transistores

| Cant. | Componente | Marca | A saber |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**o**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**o**<br>`Q6` `Q7` | **uno u otro, nunca ambos.** NDP6020P: cara superior, fácil de soldar, pero ya no se fabrica. AO3401A: cara inferior, diminuto, aún se fabrica |
| **1** | **IRLZ44N**, TO-220 | `Q3` | con L: no un IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | no un P2N2222A, sus patas están invertidas |

## Mando, zumbador y conectores

| Cant. | Componente | Marca | A saber |
|:---:|---|---|---|
| **1** | **Codificador EC11** con pulsador, vertical, eje de 20 mm | `KNOB` |  |
| **1** | **Capuchón del mando**, se encaja en el eje del codificador (6 mm) | `KNOB` | **a menudo incluido con el codificador**; misma forma de eje (en D o estriado), 16 mm de diámetro como máximo |
| **1** | **Zumbador magnético pasivo** 12 x 8,5 mm, 16 Ω | `BZ1` | patas a 7,6 mm (algunos tienen 6,5 mm) |
| **2** | **Conector JST PH**, 2 pines, acodado (S2B-PH-K) | `BATTERY` `LED STRIP` | batería y luz; con un conector con cables para la tira |
| **1** | **Tira hembra 1 x 4**, 2,54 mm, 8,5 mm de alto | `SCREEN` | para la pantalla |
| **2** | **Tira hembra 1 x 20**, 2,54 mm, 8,5 mm de alto | `CAMERA BOARD` | para la placa de la cámara, soldadas en la cara **inferior** |
| **1** | **Tira macho**, 2,54 mm, 10 pines | `TP4056` `MT3608` | cortar de uno en uno: 6 para el cargador, 4 para el elevador |
| **1** | **Tira macho 1 x 2** y su puente | `ALWAYS ON` | opcional: «ALWAYS ON», anula el corte de alimentación |

## Tornillos

| Cant. | Componente | Marca | A saber |
|:---:|---|---|---|
| **12** | **Tornillo autorroscante M3 x 8** |  | 6 para la placa, 4 para el panel, 2 para la brida |

## Dónde están las marcas

![Dónde están las marcas](../img/power-board-pcb.png)

La misma lista en [hoja de cálculo](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (en inglés).

Montaje, y qué sustituye al NDP6020P: [`pcb/README.md`](../../pcb/README.md) (en inglés).
