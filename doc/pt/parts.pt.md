<!-- made by pcb/parts_list.py: edit the texts there -->
# Placa principal: lista de componentes

Tudo o que é preciso comprar para a placa principal. A **marca** é o nome impresso na placa, junto ao lugar do componente.

> Ainda não foi fabricada nenhuma placa: coloque os seus componentes sobre a [planta à escala 1:1](../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf), impressa a 100 %, antes de encomendar.

## Módulos

| Qtd. | Componente | Marca | A saber |
|:---:|---|---|---|
| **1** | **Freenove ESP32-S3-WROOM CAM** (FNK0085), com os seus pinos | `CAMERA BOARD` | encaixa por baixo da placa |
| **1** | **Ecrã OLED 0,96"**, SSD1306, I2C, 24,7 x 27 mm | `SCREEN` | pinos pela ordem GND VDD SCK SDA |
| **1** | **Carregador TP4056 USB-C, com proteção**, 17,5 x 28 mm | `TP4056` | deve ter os pontos OUT e B |
| **1** | **Elevador MT3608, versão USB-C**, 17,5 x 30 mm | `MT3608` | **regulá-lo para 5,2 V antes de o soldar** |
| **1** | **Bateria LiPo 3,7 V, 2000 mAh** (103450) | `BATTERY` | **verificar a polaridade da ficha**: invertida, destrói o carregador |
| **1** | **Fita LED branca, 5 V**, COB, CRI 90 ou mais | `LED STRIP` | 20 cm: 4 pedaços de 5 cm, em quadrado |

## Resistências

Todas de 1/4 W, corpo de 6,3 mm. Sem sentido de montagem.

| Qtd. | Componente | Marca | A saber |
|:---:|---|---|---|
| **1** | **100 Ω** | `R7` |  |
| **3** | **1 kΩ** | `R9` `R14` `R15` | R14 e R15 só com D1 e D2 |
| **4** | **10 kΩ** | `R2` `R4` `R10` `R13` |  |
| **4** | **100 kΩ** | `R1` `R3` `R8` `R12` |  |
| **1** | **200 kΩ** | `R11` |  |

## Condensadores

| Qtd. | Componente | Marca | A saber |
|:---:|---|---|---|
| **3** | **100 nF cerâmico**, 16 V ou mais, passo de 5 mm | `C5` `C6` `C7` | C7 só com D9 |
| **1** | **100 µF eletrolítico**, 10 V ou mais, 6,3 x 11 mm | `C3` | + no ponto quadrado |
| **1** | **220 µF eletrolítico**, 10 V, 6,3 x 11 mm | `C4` | + no ponto quadrado; 11,5 mm de altura no máximo |

## Díodos e LED

| Qtd. | Componente | Marca | A saber |
|:---:|---|---|---|
| **4** | **1N4148** | `D4` `D5` `D7` `D8` | anel do lado K; D8 só com D9 |
| **2** | **1N5819** (Schottky) | `D3` `D6` | anel do lado K |
| **1** | **LED vermelho**, 3 mm | `D1` | opcional: a carregar |
| **1** | **LED verde**, 3 mm | `D2` | opcional: carregada |
| **1** | **LED RGB PL9823-F5**, 5 mm | `D9` | opcional: LED de estado |

## Transístores

| Qtd. | Componente | Marca | A saber |
|:---:|---|---|---|
| **2** | 2 x **NDP6020P**, TO-220<br>**ou**<br>2 x **AO3401A**, SOT-23 | `Q1` `Q4`<br>**ou**<br>`Q6` `Q7` | **um ou outro, nunca ambos.** NDP6020P: face superior, fácil de soldar, mas já não se fabrica. AO3401A: face inferior, minúsculo, ainda se fabrica |
| **1** | **IRLZ44N**, TO-220 | `Q3` | com L: não um IRFZ44N |
| **2** | **PN2222A**, TO-92 | `Q2` `Q5` | não um P2N2222A, cujas pernas estão invertidas |

## Botão rotativo, besouro e conectores

| Qtd. | Componente | Marca | A saber |
|:---:|---|---|---|
| **1** | **Codificador EC11** com botão, vertical, eixo de 20 mm | `KNOB` |  |
| **1** | **Capa do botão rotativo**, encaixa no eixo do codificador (6 mm) | `KNOB` | **muitas vezes fornecida com o codificador**; mesma forma de eixo (em D ou estriado), 16 mm de diâmetro no máximo |
| **1** | **Besouro magnético passivo** 12 x 8,5 mm, 16 Ω | `BZ1` | pernas a 7,6 mm (alguns têm 6,5 mm) |
| **2** | **Conector JST PH**, 2 pinos, em ângulo (S2B-PH-K) | `BATTERY` `LED STRIP` | bateria e luz; com uma ficha com fios para a fita |
| **1** | **Barra fêmea 1 x 4**, 2,54 mm, 8,5 mm de altura | `SCREEN` | para o ecrã |
| **2** | **Barra fêmea 1 x 20**, 2,54 mm, 8,5 mm de altura | `CAMERA BOARD` | para a placa da câmara, soldadas na face **inferior** |
| **1** | **Barra macho**, 2,54 mm, 10 pinos | `TP4056` `MT3608` | cortar um a um: 6 para o carregador, 4 para o elevador |
| **1** | **Barra macho 1 x 2** e o seu jumper | `ALWAYS ON` | opcional: «ALWAYS ON», anula o corte de alimentação |

## Parafusos

| Qtd. | Componente | Marca | A saber |
|:---:|---|---|---|
| **12** | **Parafuso autorroscante M3 x 8** |  | 6 para a placa, 4 para o painel, 2 para a braçadeira |

## Onde estão as marcas

![Onde estão as marcas](../img/power-board-pcb.png)

A mesma lista em [folha de cálculo](../../pcb/fabrication/reef_colorimeter_power_bom.csv) (em inglês).

Montagem, e o que substitui o NDP6020P: [`pcb/README.md`](../../pcb/README.md) (em inglês).
