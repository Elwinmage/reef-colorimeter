[← Voltar à página principal](README.pt.md)

[<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/>](../en/guide.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/>](../fr/guide.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/>](../de/guide.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/>](../es/guide.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/>](../it/guide.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/>](../nl/guide.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/>](../pl/guide.pl.md) <img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>

# Colorímetro de recife: montagem, configuração e utilização

> Traduzido do [guia em inglês](../en/guide.md); em caso de diferença, vale
> esse.

O colorímetro lê os testes colorimétricos da água (nitrato, nitrito, iodo…)
no lugar do olho: o frasco fica numa câmara fechada, sempre sob a mesma luz,
uma câmara fotográfica fotografa-o e compara a sua cor com a escala do kit,
fotografada uma única vez.

> **Estado.** O firmware compila para as duas placas e a sua lógica é testada
> num computador com uma câmara simulada, mas **nada funcionou ainda numa
> placa real**, e nenhuma peça foi impressa. Veja *Limites conhecidos*.

![Montagem e utilização do colorímetro, 2 minutos](../img/video-en.webp)

**Vídeo (2 min, legendas em inglês):** a câmara montada peça a peça, três
frascos lidos, e depois o Home Assistant e o doseamento assistido. Também
[com legendas em francês](../img/video-fr.webp).

## 1. Três maneiras de o usar

O mesmo firmware faz as três, ao mesmo tempo:

| | O que é preciso | Como |
|---|---|---|
| **Sozinho** | um ecrã e 1 a 3 botões | escolher o teste, lançar temporizadores e medir com os botões, ler o valor no ecrã |
| **Portátil** | um telemóvel | o aparelho abre o seu próprio Wi-Fi e serve a sua página: tudo pelo navegador, sem Home Assistant, sem rede |
| **Home Assistant** | a integração ESPHome | entidades, ações, cartão Lovelace; valores registados no reeftank |

Nos três casos os valores vão para o Home Assistant assim que este está
acessível; caso contrário esperam no aparelho (até 50) e partem quando ele
volta, com a sua data. Sem rede o aparelho não tem relógio: a página dá-lhe a
hora do telemóvel quando é aberta, e os valores anteriores são datados pela sua
idade enquanto o aparelho não reiniciar.

## 2. A montagem mínima

O que é preciso para medir, e nada mais: a câmara impressa, uma placa com
câmara e uma iluminação. Sem ecrã nem botões, tudo se faz a partir da página
do aparelho (telemóvel ou computador) ou do Home Assistant. Tudo o resto é uma
opção, que se acrescenta quando se quiser (§3). As referências de todas as
peças estão reunidas em §3.10.

| | O que é preciso |
|---|---|
| Placa | uma **Freenove ESP32-S3-WROOM CAM** ou uma **Seeed XIAO ESP32S3 Sense**, alimentada pelo seu cabo USB |
| Luz | 20 cm de **fita LED COB branca de 5 V**, CRI 90 ou mais, 4000 a 5000 K, 8 mm de largura, a cortar em quatro pedaços de 5 cm; um MOSFET de nível lógico para a comutar (IRLZ44N, ou um módulo duplo AOD4184); duas resistências, 220 Ω e 10 kΩ |
| Peças impressas | a campânula `01`, a gaveta `02`, a placa do frasco `03`, a placa de calibração de cada marca de kit (`04` Red Sea, `05` Colombo), o difusor `06`, o chapéu `07`, o suporte da placa `08` e a sua braçadeira `12` |
| Pequeno material | dois quadrados de 20 mm de cartolina cinzenta mate (as testemunhas da placa do frasco), cola, dois parafusos autorroscantes M3 x 8 (a braçadeira), dois pedaços de filamento de 1,75 mm (os pinos de centragem do suporte) |

**Montagem.** A campânula assenta na mesa, o difusor por cima, o chapéu no
topo, com a luz colada dentro da sua moldura. A placa vai no seu suporte,
colado na tampa (abaixo). A gaveta entra pela frente com uma placa branca.
Impressão, pormenores e medidas a ajustar:
[`cad/README.md`](../../cad/README.md).

**O suporte da placa** (peças `08` e `12`, para a placa Freenove).

![O suporte da placa](../img/board-holder.png)

*À esquerda, o suporte na tampa; à direita, a placa no lugar. 1 ganchos da
antena, 2 alojamento e assento da câmara, 3 faces onde assentam a blindagem e
as fichas USB, 4 batentes da frente, 5 batentes de trás, 6 colunas da
braçadeira, 7 pinos de centragem, 8 braçadeira.*

![O suporte da placa, em corte ao longo da placa](../img/board-holder-section.png)

*Corte ao longo da placa, antena à esquerda. 1 gancho, 2 câmara no seu
assento, 3 objetiva no furo da tampa, 4 blindagem do módulo na sua face,
5 ficha USB na sua face, 6 lábio da braçadeira nas costas da placa, 7 pino de
centragem. O grande retângulo verde atrás é uma fila de pinos.*

A placa fica **câmara para baixo, pinos para cima**, fichas USB para trás. A
blindagem do seu módulo e as suas duas fichas USB assentam em duas faces do
suporte; as soldaduras dos pinos não tocam em nada. A câmara, solta na ponta
do seu cabo plano, desce para um alojamento cujo fundo é o seu assento: é esse
alojamento, e não a placa, que põe a objetiva no eixo.

1. **Colar o suporte.** O seu contorno está gravado na tampa, e dois furos
   cegos de 2 mm coincidem aí com os do suporte: meta neles dois pedaços de
   filamento de 1,75 mm, com 6 mm de comprimento, que mantêm o suporte no lugar
   enquanto a cola seca. O alojamento da câmara fica por cima do furo da tampa.
2. **Segurar a placa inclinada**, a ponta USB levantada cerca de 30 graus, e
   deslizá-la ao comprido até a antena ficar sob os dois ganchos.
3. **Baixar a placa.** A câmara entra no seu alojamento pelo lado das fichas
   USB (o alojamento é 1,8 mm mais comprido desse lado para isso) e a placa
   assenta entre os seus quatro batentes. Se a câmara, pendurada no cabo, não
   entrar sozinha, guie-a pelo lado do suporte, que está aberto. O cartão de
   memória pode ficar na sua ranhura.
4. **Aparafusar a braçadeira** nas suas duas colunas, o lábio nas costas da
   placa, entre as duas filas de pinos: dois parafusos M3 x 8, com suavidade. O
   lábio toca na placa antes de os pés tocarem nas colunas: são os parafusos
   que seguram a placa.

Para tirar a placa: os dois parafusos, a braçadeira, e depois levantar a
ponta USB; os fios podem ficar ligados. As fichas USB ficam livres sob a
braçadeira, e o entalhe da plataforma deixa um cabo chegar a qualquer uma
delas.

Os botões BOOT e RST da placa, e os seus LED, ficam por baixo, fora de
alcance. Grave a placa antes de a montar, ou pela ficha marcada `USB-UART` nas
costas da placa (legível com a placa no lugar), que deverá pô-la sozinha em
modo de gravação; as atualizações seguintes passam pelo Wi-Fi.

> **Duas medidas a verificar antes de imprimir.** A altura da base quadrada da
> câmara (`cam_sq_h`, 2,5 mm, estimada a partir de uma foto): o assento está
> 0,3 mm mais baixo; com uma base mais alta a placa assentaria na câmara, com
> uma mais baixa a câmara teria folga. E a altura da blindagem e das fichas
> USB acima da placa (`comp_h`, 3,2 mm): pouse a placa plana numa mesa, câmara
> à parte; as duas devem tocar-lhe ao mesmo tempo.

Deixada solta, a câmara é segura pelo seu alojamento em três lados e pela
blindagem por cima; do lado das fichas USB fica-lhe 1,8 mm. Um pedaço de fita
fina de dupla face entre ela e a blindagem tira essa folga: cole-o na primeira
montagem, com a câmara no seu alojamento, para que fique no sítio certo.

A XIAO ainda não tem suporte.

**Luz.** Quatro pedaços de fita de 5 cm, cortados nas marcas, um no centro de
cada parede interior da moldura do chapéu, ligados em paralelo: os `+` juntos,
os `-` juntos. Não é preciso dar a volta a toda a moldura: para uma fita de
8 W por metro, quatro pedaços consomem cerca de 0,3 A, o perímetro inteiro
0,8 A (veja a potência por metro da sua).

Nada de LED RGB endereçáveis (WS2812, «NeoPixel») para esta luz. O seu branco
é feito de três bandas estreitas, vermelha, verde e azul: o frasco e a escala
impressa, feitos para se parecerem sob uma luz branca contínua, já não se
comparam tão bem. E a sua regulação de intensidade corta a luz aos bocados, o
que deixa bandas nas fotos.

**Ligações.**

1. O `+` dos pedaços aos 5 V.
2. O `-` dos pedaços ao dreno do MOSFET; a fonte do MOSFET a GND, a mesma GND
   da placa.
3. A porta do MOSFET ao pino da luz (GPIO14 na Freenove, GPIO1 / D0 na XIAO)
   através da resistência de 220 Ω, e a de 10 kΩ entre a porta e GND: mantém a
   luz apagada enquanto a placa arranca.

Um módulo de relé de 5 V no lugar do MOSFET também funciona (pacote
`light-relay`, §3.5); e a placa de alimentação de `pcb/` tem o seu próprio
MOSFET.

Evite os módulos «IRF520»: esse MOSFET é feito para 10 V na porta, com os
3,3 V da placa conduz mal. Mantenha a luz a 100 %: atenuado, um LED cintila e
deixa bandas nas fotos.

**Firmware.** Uma imagem pronta (§4), ou um YAML de quatro pacotes:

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

**O que se obtém.** A página do aparelho faz tudo: preparação do posto,
calibração, temporizadores, medição, histórico (§5 e §6). O Home Assistant
recebe os valores, com as suas entidades e o seu cartão Lovelace (§7). O que
falta sem opções: dispensar o telemóvel (ecrã e botões), ouvir o fim de um
temporizador (som), sair da tomada (bateria).

## 3. Opções

Cada opção acrescenta-se à parte: um pacote ESPHome (uma linha no YAML),
alguns fios e, para as que se veem, uma peça ou uma opção do modelo CAD.

| Opção | O que traz | Peças | Pacote ESPHome | CAD |
|---|---|---|---|---|
| [Interruptor da gaveta](#31-interruptor-da-gaveta-a-gaveta-está-fechada) | nenhuma medição com a gaveta aberta; a medição arranca quando ela fecha | um interruptor reed e um íman | `sled-switch` | alojamentos na campânula e na gaveta (`sled_switch`) |
| [Ecrã](#33-ecrã) | ler o teste e o valor no aparelho | OLED I2C de 0,96", 0,91" ou 1,3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | plataforma `09` e painel `10` (`deck_screen`) |
| [Botões](#34-botões) | escolher o teste, lançar temporizadores e medir sem telemóvel | 1 a 3 botões de pressão, ou um botão rotativo | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | painel `10` (`deck_buttons`) |
| [Bateria](#35-bateria-e-carga) | sem tomada | LiPo 1S, carregador, elevador de 5 V | `battery` | suporte `11` e ficha de carga (`deck_battery`) |
| [Som](#36-som-bipe-ou-voz) | ouvir o fim de um temporizador | besouro passivo, ou amplificador I2S e altifalante | `buzzer`, `speaker`, `voice-fr`, `voice-en` | plataforma `09` (`deck_sound`) |
| [LED de estado](#37-led-de-estado) | o estado num relance | um LED RGB endereçável | `led-rgb` | painel `10` (`deck_leds`) |
| [Cartão de memória](#38-cartão-de-memória) | guardar as fotos de calibração e as últimas medições | um cartão micro-SD | `sd-card-freenove`, `sd-card-xiao` | |

As opções do modelo CAD (`sled_switch`, `deck_...`) escolhem-se ao executar o
script que gera as peças, veja [`cad/README.md`](../../cad/README.md). Os
ficheiros do repositório são os dos valores por omissão: interruptor da
gaveta, ecrã de 0,96", três botões, um LED, besouro, bateria.

### 3.1 Interruptor da gaveta: a gaveta está fechada?

Um interruptor indica se a gaveta está empurrada até ao fim. Com a gaveta
aberta a medição é recusada; quando fecha sobre um frasco que esperava o seu
temporizador, a medição arranca sozinha (definição *Medir ao fechar a gaveta*:
nunca, quando um frasco está pronto, sempre).

![Interruptor da gaveta](../img/sled-switch.png)

*O aparelho visto de trás e de baixo. 1: o interruptor reed no seu alojamento.
2: a ranhura dos seus fios. 3: o íman sob o fundo da gaveta.*

**Peças**: um interruptor reed de vidro de 2 x 14 mm, normalmente aberto, com
sensibilidade de 10-15 AT: a peça habitual é o MKA-14103, vendido em lotes; da
Littelfuse, o FLEX-14-10-15, de terminais mais flexíveis. Um íman de neodímio
em disco de 10 x 2 mm; dois fios finos.

**Colocação.**

1. Cole o íman no alojamento redondo sob o fundo da gaveta, no seu bordo
   traseiro. Não pode sobressair: a gaveta desliza na mesa.
2. O interruptor reed fica no alojamento da parede traseira da campânula. O
   alojamento está aberto para fora e fechado do lado da câmara: a parede
   continua estanque à luz. Corte os terminais a 3 mm e solde um fio a cada
   um: o vidro vai para o centro do alojamento, o que deixa esse espaço em cada
   ponta. O fio do terminal de baixo volta a subir por cima do vidro. Nunca
   dobre um terminal mesmo junto ao vidro (segure-o com um alicate entre o
   vidro e a dobra): o vidro racha.
3. Os dois fios sobem pela ranhura, pela campânula e depois pelo chapéu,
   passam sob a saia da plataforma e chegam à tampa. Uma fita preta por cima
   segura-os.
4. Um fio ao pino do interruptor, o outro a GND.

**Antes de colar**, verifique com um multímetro (continuidade) que o
interruptor fecha com a gaveta empurrada e abre logo que ela é puxada um ou
dois centímetros. Se não fechar, empurre o interruptor reed até ao fundo do
seu alojamento, ou use um íman maior (`mag_d`).

O interruptor indica que a gaveta está empurrada, não que está fechada ao
milímetro: segundo o cálculo fecha alguns milímetros antes do batente. Se
ficar fechado longe demais, um interruptor reed menos sensível (15-20 AT)
reduz essa margem.

**Pino**: por omissão o pino do botão C (GPIO42 na Freenove, GPIO4 na XIAO),
portanto dois botões no máximo com o interruptor. Dê-lhe outro pino livre com
`sled_pin`. Não o GPIO0: um interruptor fechado ao ligar impediria a placa de
arrancar.

**CAD**: `sled_switch` = 1 (por omissão) abre o alojamento do interruptor
reed, a ranhura e o alojamento do íman; 0 deixa a campânula e a gaveta lisas.
As medidas seguem as suas peças: `reed_l`, `reed_w`, `reed_depth` para o
interruptor reed, `mag_d`, `mag_t` para o íman, `sw_off` para deslocar o
conjunto ao longo da parede. Um microinterruptor também serve para o firmware,
mas não há nada desenhado para ele.

> A posição do íman em relação ao interruptor reed é calculada (o íman está
> 7 mm à frente do interruptor reed e 3,5 mm abaixo do fundo do seu
> alojamento), não experimentada: daí a verificação com o multímetro. Um íman
> de 8 x 2 mm está mais perto do limite.

### 3.2 A plataforma superior

O ecrã, os botões, o LED e o som montam-se na **plataforma** (`09`), uma
cobertura que assenta na tampa por cima da eletrónica, e no seu **painel**
(`10`), aparafusado por cima. A plataforma também esconde a bateria. Sem ela a
placa fica simplesmente no seu suporte, à vista.

![Plataforma superior, vista explodida](../img/top-deck-exploded.png)

Nada a colar: a plataforma é segura pela sua saia à volta do chapéu, o painel
por quatro parafusos autorroscantes M3 x 8. Tudo se liga no painel, pousado na
mesa, antes de o aparafusar. Dezasseis painéis estão prontos a imprimir em
`cad/exports/stl/panels/`: cada ecrã (nenhum, 0,96", 0,91", 1,3") com 0 a 3
botões. Meça o seu módulo de ecrã antes de imprimir: as placas destes pequenos
ecrãs mudam de um fabricante para outro.
Outros quatro têm o botão rotativo em vez dos botões (`panel_*_knob.stl`).

### 3.3 Ecrã

Um pequeno ecrã OLED I2C mostra o teste selecionado, os temporizadores e o
valor.

![Ecrã de 0,96"](../img/screen-096.png)

| Módulo | Pacote | CAD |
|---|---|---|
| 0,96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0,91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1,3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Ligações**: VCC a 3V3, GND, SDA e SCL (GPIO21 / GPIO47 na Freenove,
GPIO5 / GPIO6 na XIAO).

**CAD**: a placa do ecrã de 0,96" aparafusa-se sob a janela pelos seus quatro
furos (a 20 x 22 mm) em quatro pilares da altura do seu vidro, com parafusos
autorroscantes M2 x 4: o vidro fica contra o painel. Os outros ecrãs encaixam
numa pequena moldura sob a janela, duas gotas de cola seguram-nos.

### 3.4 Botões

Um, dois ou três botões, ou um botão rotativo, para fazer tudo sem telemóvel:
escolher o teste, lançar um temporizador, medir. O que cada pressão faz está
em §6.

**Peças**: botões de pressão ligados entre o seu pino e GND (o pull-up é
interno). Os interruptores de teclado mecânico (tipo Cherry MX) são uma boa
escolha: encaixam no painel e levam uma tecla. Os botões redondos de painel de
12 mm também servem (`deck_button_type` = 2). O botão rotativo é um
codificador rotativo com botão de pressão (EC11, KY-040), no lugar dos botões.

**O botão rotativo no painel** (`deck_button_type` = 3, por omissão): o seu
casquilho passa num furo de 7,4 mm e a porca aperta-o por cima. Por baixo, um
anel pouco fundo recebe o seu pequeno ressalto anti-rotação, seja qual for a
posição (`enc_lug_r`, a 6 mm do eixo: confirme no seu, ou corte o ressalto e
ponha `enc_lug_depth` = 0). O corpo desce 12 mm sob o painel, sem tocar em
nada na plataforma.

![Painel com o ecrã e o botão rotativo, visto de baixo](../img/panel-knob.png)

*Visto de baixo. 1 pilares da placa do ecrã, 2 placa do ecrã, 3 botão
rotativo, 4 anel do ressalto à volta do furo do casquilho.*

**Ligar o botão rotativo.** Um EC11 nu tem três pinos de um lado e dois do
outro. Dos três, o do meio (C) vai a GND e os outros dois (A, B) aos pinos da
tabela; os dois pinos do outro lado são o botão de pressão, um a GND e outro
ao pino do botão A. Não é preciso resistência, os pull-up são internos. Num
módulo KY-040: `CLK` é A, `DT` é B, `SW` o botão de pressão, `GND` a GND, e
`+` a 3,3 V, nunca a 5 V (as suas resistências de pull-up poriam 5 V nos pinos
do ESP32); `+` também pode ficar desligado.

Um clique tem de avançar um teste. Se um clique salta um teste ou uma vez em
duas não faz nada, ajuste `encoder_resolution`: `"1"` (por omissão) para o
EC11 habitual de 20 cliques e 20 impulsos por volta e para o KY-040, `"2"`
para o EC11 de 30 cliques e 15 impulsos. Se a lista andar ao contrário, troque
os fios A e B (ou `encoder_a_pin` e `encoder_b_pin`).

| | Freenove | XIAO | Pacote |
|---|---|---|---|
| Botão A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Botão rotativo A / B (o seu botão de pressão é o botão A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

Para um primeiro ensaio com a Freenove sem soldar, placa na mesa:
`button_a_pin: GPIO0` (o botão BOOT da placa) com `buttons-1`. Com a placa no
suporte, este botão fica por baixo.

Um teclado de macros USB de três teclas não serve: é um teclado USB, e o
firmware não tem anfitrião de teclado USB. Três interruptores de teclado
ligados a GPIO dão a mesma sensação.

**CAD**: `deck_buttons` (0 a 3) e `deck_button_type`.

### 3.5 Bateria e carga

Com bateria, o aparelho vai para qualquer lado. O pacote `battery` dá o nível
da bateria e inclui o sono profundo (pacote `sleep`): o aparelho adormece ao
fim de cinco minutos sem atividade (`sleep_after`, alterável no menu,
*Settings > Sleep after*, ou na página), quando se escolhe *Power off* no menu
e quando a bateria está vazia (`battery_empty`, 3,35 V). O botão A (o premir
do botão rotativo) acorda-o, por isso é preciso pelo menos um botão ou o botão
rotativo, num pino RTC (GPIO0 a GPIO21). Sozinho nunca adormece durante uma
medição, um temporizador, um frasco à espera, uma pergunta no ecrã ou com o
menu aberto. *Power off* adormece-o mesmo assim, após confirmação: os
temporizadores em curso perdem-se, como em cada reinício. O pacote `sleep`
sozinho dá o sono profundo sem o nível da bateria.

A dormir, o ESP32-S3 consome uns dez µA e o ecrã está desligado, mas o que
continua alimentado continua a consumir: o LED de alimentação da placa, o de
um módulo de relé, o elevador, o regulador do ecrã (alguns mA no total). Para
um aparelho guardado durante semanas, corte a bateria com um interruptor.

![Sob a plataforma](../img/top-deck-inside.png)

*A plataforma aberta: a bateria no seu tabuleiro, o carregador atrás, a sua
ficha USB-C na parede traseira, o elevador à frente da placa da câmara, o
relé à direita.*

**A bateria**: uma LiPo plana de uma célula (3,7 V). O suporte é feito para
uma 103450 (52 x 35 x 10 mm, cerca de 2000 mAh); `batt_l` e `batt_w` adaptam-no
a outra.

**Com a placa Freenove**, que não tem carregador, são precisos dois módulos:

- um **carregador TP4056 USB-C, com proteção** (28 x 17,5 mm);
- um **elevador de 5 V**: um MT3608, ou um elevador de saída fixa de 5 V de
  pelo menos 1 A.

Ligações:

1. a bateria em `B+` e `B-` do carregador;
2. `OUT+` e `OUT-` do carregador na entrada do elevador;
3. a saída do elevador em `5V` e `GND` da placa, e na fita LED;
4. para o nível: duas resistências de 100 kΩ em série entre `B+` e GND, o seu
   ponto médio em GPIO2.

> **Ajuste o MT3608 antes de ligar a placa.** A sua saída é regulável e pode
> chegar aos 28 V: rode o seu parafuso com um multímetro na saída até ler 5,0 a
> 5,1 V, e só então ligue. Um elevador de saída fixa não precisa de ajuste.

A evitar: os módulos «power bank» com o chip IP5306. Cortam a saída quando se
consomem menos de 50 mA durante uns trinta segundos: em repouso, o aparelho
perderia a alimentação e o botão A já não o acordaria.

**Onde vai cada coisa.** Com a Freenove, cada módulo tem a sua própria peça
colada na tampa, dentro de um contorno gravado, e uma calha de cabos liga-os
(`deck_power` = 1, por omissão):

![A alimentação na tampa, vista de cima](../img/power-layout.png)

*Visto de cima, sem a plataforma. 1 ficha USB-C (a do carregador),
2 carregador, 3 bateria, 4 elevador, 5 relé da luz, 6 calha, 7 furo dos fios
da fita LED, 8 placa da câmara. Laranja: lado da bateria (3,7 V); vermelho:
5 V; amarelo: fita LED; azul tracejado: comando do relé. Cada cor é um par de
fios (`+` e GND), exceto o comando.*

![O mesmo em perspetiva](../img/power-modules.png)

- **Ficha USB-C**: a do próprio carregador. Sai um pouco além da face
  traseira do chapéu, num entalhe da plataforma aberto em baixo: a plataforma
  sai sem lhe tocar. Tudo é alimentado e carregado por ela. (`usbc_panel` = 1
  repõe uma ficha de painel numa peça própria, `13`, ligada a `IN+` / `IN-`
  do carregador.)
- **Carregador**: no seu alojamento atrás da bateria, ficha para trás.
- **Elevador MT3608** (`14`, 30 x 17,5 mm): numa moldura à frente da placa da
  câmara, sob o painel. A sua entrada (`VIN`, o lado da sua própria ficha
  USB-C, que fica sem uso) à esquerda, para o carregador; a saída à direita;
  o trimmer para trás.
- **Relé** (`15`): à direita da placa da câmara, pinos `S + -` para a frente,
  borne de parafuso para trás. Para uma placa com um furo em cada canto (relé
  JQC3F, `relay_holes` = 4): quatro pilares com um pino em cada furo; uma gota
  de cola quente segura-a de vez. As suas medidas vêm de uma foto (26 x 34 mm,
  furos a 3 mm das bordas): **meça a placa** antes de imprimir a peça `15`
  (`relay_w`, `relay_l`, `relay_hole_edge`). A placa estreita com
  optoacoplador e dois furos é `relay_holes` = 2.
- **Calha** (`16`): uma só peça, de trás da bateria ao elevador e depois ao
  relé. Linguetas seguram os fios; saem por cima da parede onde for preciso.
- **Fios da fita LED**: sobem por um furo de 6 mm na tampa, logo atrás do
  borne do relé (`led_cable` = 1), em vez de saírem por trás do chapéu.
- **Besouro**: no seu anel sob a plataforma, a 20 mm da borda direita: fica
  3 mm acima do relé.

**Ligações** (as cores do desenho):

1. nada a ligar para o USB: a ficha do carregador é a do aparelho;
2. bateria a `B+` / `B-`;
3. `OUT+` / `OUT-` do carregador a `VIN+` / `VIN-` do elevador, pela calha;
4. `OUT+` / `OUT-` do elevador (regulado para 5,0-5,1 V antes de ligar seja o
   que for) a `5V` e `GND` da placa, pela calha (estes dois pinos estão no fim
   da fila esquerda, lado USB); e a `+` / `-` do relé, e ao seu contacto `COM`;
5. contacto `NO` do relé ao `+` da fita; o `-` da fita a GND;
6. `S` do relé ao pino da luz (GPIO14 na Freenove);
7. divisor da bateria em GPIO2, como acima.

> **Com uma ficha de painel** (`usbc_panel` = 1), se nada acontecer com um
> carregador USB-C e um cabo C-C, faltam à ficha as resistências que anunciam
> um aparelho ao carregador: use um cabo A-C, que funciona sempre.

**Relé no lugar do MOSFET.** Um relé só faz ligado e desligado, e dá um
estalido a cada foto; a sua bobina consome cerca de 70 mA enquanto a luz está
acesa. No YAML, o pacote `light-relay` substitui `light`. A maioria destes
módulos ativa-se quando a entrada está em alto; se o seu se ativa em baixo,
defina `light_relay_inverted: "true"` e verifique que solta com o pino a
3,3 V: alguns módulos de 5 V ficam ativados, e precisam então de um
transístor.

**Um besouro de 12 x 8,5 mm** é muito provavelmente um besouro magnético
passivo «12085» de 16 ohms: precisa de um transístor (um S8050 ou um 2N2222,
1 kohm na base, um díodo 1N4148 em paralelo com o besouro), e não do pino
diretamente.

**A placa principal** (`deck_power` = 2) reúne tudo numa só placa de
100 x 100 mm, em [`pcb/`](../../pcb/README.md): carregador, elevador, corte de
alimentação (quase nenhum consumo quando desligada), luz, besouro, e também o
ecrã e o botão rotativo, mesmo por baixo do painel. Tudo se solda com ferro de
soldar; o carregador e o elevador continuam a ser os módulos USB-C TP4056 e
MT3608, soldados em pinos. A placa da câmara encaixa por baixo, e o conjunto
aparafusa-se em seis colunas (`17`). Só a bateria e a fita LED levam fios, cada
uma no seu conector. Ajuste o elevador para 5,2 V antes de o soldar e verifique
a polaridade da ficha da bateria.

[**Lista de componentes**](parts.pt.md)

![A placa principal na caixa](../img/power-board-case.png)

Firmware: `main-board` substitui `battery`, `sleep`, `power-latch` e `light`
(retire-os, e também `light-relay`). O nível da bateria aparece no canto superior
direito do ecrã, em *Settings > System*, no Home Assistant e no cartão; com
`led-rgb`, o LED indica-o no arranque (verde, laranja, vermelho, branco em USB) e
depois pisca a vermelho quando está quase vazia. É uma estimativa. Imprima `09`, `10`, `11` e `17` a partir de
`cad/exports/power-board/`; um chapéu já impresso pode ficar, só mudam as suas
marcas gravadas. Os ficheiros Gerber e a lista de componentes estão prontos,
mas ainda não foi fabricada nenhuma placa: veja
[`pcb/README.md`](../../pcb/README.md).

**Com a XIAO**, nenhum módulo: a placa tem o seu próprio carregador. A bateria
solda-se nas pastilhas `BAT+` e `BAT-` sob a placa e carrega pela ficha USB-C
da placa, devagar (cerca de 100 mA: umas vinte horas para 2000 mAh; basta uma
bateria de 500 a 1000 mAh). Mas com bateria a XIAO já não dá 5 V: a luz
precisa do seu próprio elevador de 5 V, entre `BAT+` e o `+` da fita
(ajustado antes, como acima). O divisor continua a ser preciso para o nível,
em GPIO9 (D10); com o cartão de memória esse pino está ocupado: indique outro
com `battery_pin`.

Sem o divisor o nível mostrado não quer dizer nada, mas o repouso funciona.

**CAD**: `deck_battery` = 1 (por omissão) dá o suporte da bateria, o
alojamento da placa do carregador (`chg_board_l`, `chg_board_w`) e o entalhe
da sua ficha na traseira da plataforma; 2 dá só o suporte, para a XIAO; 0
nada. O suporte (`11`) cola-se na tampa, dentro do seu contorno gravado. A
placa do carregador desliza para trás da bateria, ficha para trás; os fios da
bateria passam pela abertura da parede entre as duas, os fios para a placa por
cima da parede direita do alojamento, aí mais baixa. O elevador fixa-se ao
lado com fita de dupla face. Não há interruptor geral.

### 3.6 Som: bipe ou voz

- **Besouro passivo** (piezo sem oscilador), pacote `buzzer`: apita no fim de
  um temporizador, para os lembretes e a cada resultado. GPIO3 na Freenove,
  GPIO43 (D6) na XIAO.
- **Altifalante**, pacote `speaker`, no lugar do besouro: um amplificador I2S
  MAX98357A e um pequeno altifalante (4 ou 8 ohms, 28 mm). O aparelho passa a
  ser um leitor multimédia do Home Assistant, que o pode pôr a dizer «O iodo
  está pronto para a medição» (§7).
- **Voz sem Home Assistant**, pacotes `voice-fr` e `voice-en`: o mesmo
  altifalante, com frases guardadas no firmware.

Besouro ou altifalante: um ou outro. Na Freenove o amplificador usa os pinos
da ranhura do cartão de memória: altifalante **ou** cartão.

**CAD**: `deck_sound` = 1 (besouro de 12 mm) ou 2 (altifalante de 28 mm): um
anel sob o topo da plataforma, por trás de furos.

### 3.7 LED de estado

Um LED RGB endereçável indica o estado à distância (as cores estão em §6),
pacote `led-rgb`. A Freenove tem um na placa (GPIO48), mas fica escondido sob
a plataforma: para o ver, ligue um no furo do painel. Na XIAO: GPIO44 (D7).

O furo do painel tem 5,2 mm (`led_d`): é feito para um LED endereçável **de
furo passante de 5 mm** (PL9823, APA106), metido por baixo. Um píxel WS2812B
na sua pequena placa redonda (cerca de 10 mm), colado sob o furo, também
serve. Uma barra de 8 LED (51 x 10 mm) é comprida demais para o painel por
omissão: ficam 22 mm entre o ecrã e o terceiro botão.

**Ligações**: 5 V, GND, e a entrada de dados (DIN) no pino.

**Ordem das cores**: `rgb_led_order: RGB` para um LED de furo passante de
5 mm; `GRB`, por omissão, para um WS2812. Com a ordem errada o vermelho e o
verde trocam: um resultado `ok` acenderia a vermelho.

**CAD**: `deck_leds` = 0, 1 ou 3 furos.

### 3.8 Cartão de memória

Com um cartão micro-SD (FAT32) o aparelho guarda as fotos de cada calibração e
as últimas medições de cada teste (§6). Na Freenove vai na ranhura da placa
(pacote `sd-card-freenove`); na XIAO, na ranhura da placa de expansão Sense
(pacote `sd-card-xiao`).

### 3.9 Pinos, e o que não vai junto

Pinos por omissão; cada um muda-se com uma substituição (`light_pin`,
`button_a_pin`, `sled_pin`, `battery_pin`…), veja §4.

| Função | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Luz | GPIO14 | GPIO1 (D0) |
| Ecrã SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Botão A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Botão rotativo A / B (o seu botão de pressão é o botão A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Interruptor da gaveta | GPIO42 (o pino do botão C) | GPIO4 (o pino do botão C) |
| Besouro | GPIO3 | GPIO43 (D6) |
| LED RGB | GPIO48 (na placa) | GPIO44 (D7) |
| Medição da bateria | GPIO2 | GPIO9 (D10) |
| Amplificador I2S LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Cartão de memória | ranhura da placa: GPIO38 / 39 / 40 | placa de expansão: GPIO7 / 8 / 9 / 21 |

O que não vai junto:

- o interruptor da gaveta e um terceiro botão (mesmo pino), a não ser que o
  interruptor tenha outro pino;
- interruptor da gaveta e botão rotativo: o contacto B do botão rotativo está
  nesse mesmo pino. Dê outro ao interruptor da gaveta com `sled_pin`, por
  exemplo o pino da medição da bateria quando o nível não é medido (GPIO2 na
  Freenove; GPIO9 na XIAO, que o cartão de memória também ocupa);
- besouro e altifalante;
- na Freenove, altifalante e cartão de memória (mesmos pinos);
- na XIAO o cartão de memória ocupa D8 a D10: nem altifalante nem medição da
  bateria nesses pinos.

O ESPHome avisa que o GPIO3 (o besouro da Freenove) é um pino de arranque
(strapping): inofensivo para uma saída que em repouso está em baixo.

### 3.10 Lista de peças, com referências

Para a placa principal (`deck_power` = 2), ver a sua própria lista: [**Lista de componentes**](parts.pt.md).

Referências anotadas em dezembro de 2026. As peças sem marca (ecrãs, módulos
carregadores, fitas) mudam de um vendedor para outro: verifique as suas
medidas antes de imprimir. Nenhuma foi ainda experimentada com o aparelho.

**Montagem mínima**

| Peça | Referência | Qtd. | Notas |
|---|---|---|---|
| Placa com câmara | Freenove ESP32-S3-WROOM CAM, ref. **FNK0085**; ou Seeed Studio XIAO ESP32S3 Sense, ref. **113991115** | 1 | A variante de 16 MB da Freenove (FNK0085B) também serve. A XIAO Sense vem com a sua câmara e a placa micro-SD; o seu sensor é um OV2640 ou um OV3660 conforme o lote |
| Fita LED | fita COB («FCOB») branca de **5 V**, 320 LED/m, CRI 90 ou mais, 4000 K, 8 mm de largura; por exemplo SuperLightingLED FSLDRCOB-5V | 20 cm | quatro pedaços de 5 cm |
| MOSFET | **IRLZ44N** (encapsulamento TO-220); ou um módulo pronto a ligar «dual AOD4184» (34 x 17 mm), comutado com 3,3 V | 1 | nenhum módulo IRF520 |
| Resistências | 220 Ω e 10 kΩ, 1/4 W | 1 + 1 | com o IRLZ44N |
| Testemunhas cinzentas | cartolina cinzenta neutra 18 % (cartão cinzento de fotógrafo) | 2 quadrados de 20 mm | |
| Filamento | preto mate para a campânula, a gaveta e o chapéu; branco mate para as placas; natural ou branco para o difusor de 0,8 mm | | PLA ou PETG |
| Alimentação | carregador USB de 5 V, 1 A ou mais, e o seu cabo USB-C | 1 | |
| Suporte da placa | parafusos autorroscantes M3 x 8; filamento de 1,75 mm | 2 parafusos, 2 pedaços de 6 mm | a braçadeira da placa Freenove; os pinos de centragem do suporte |

**Opções**

| Opção | Peça | Referência | Qtd. |
|---|---|---|---|
| Interruptor da gaveta | interruptor reed | **MKA-14103**, classe 10-15 AT; ou Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | íman | neodímio N35, disco de 10 x 2 mm | 1 |
| Plataforma superior | parafusos do painel | M3 x 8 autorroscantes | 4 |
| Ecrã | módulo OLED I2C de 4 pinos | 0,96" SSD1306 128x64; ou 0,91" SSD1306 128x32; ou 1,3" SH1106 128x64 | 1 |
| Botões | interruptores de teclado | Cherry MX ou compatíveis (Gateron, Kailh), montagem em placa, com as suas teclas | 1 a 3 |
| | ou botões redondos | **PBS-33B** (furo de 12 mm) | 1 a 3 |
| | ou botão rotativo | codificador EC11, ou módulo KY-040 (com a porca no painel, `deck_button_type` = 3) | 1 |
| Bateria | bateria | LiPo **103450**, 3,7 V, 2000 mAh, com circuito de proteção; por exemplo Jauch LP103450JH+PCM+PTC | 1 |
| | carregador (Freenove) | **módulo TP4056 USB-C com proteção** (chips TC4056A e DW01A), 28 x 17,5 mm: a sua ficha é a do aparelho | 1 |
| | elevador de 5 V | módulo **MT3608** com entrada USB-C, 30 x 17,5 mm (a regular), ou elevador de 5 V fixo de 1 A ou mais | 1 |
| | ficha de painel | **ficha USB-C fêmea de encaixe, 2 fios** (furo de 13,5 x 5,45 mm, flange de 17,7 x 9,4 mm) (só com `usbc_panel` = 1) | 1 |
| | no lugar do MOSFET | **placa de relé de 5 V, 1 canal**, com um furo em cada canto (relé JQC3F-05VDC-C, pinos S + -); ou a estreita com optoacoplador (SRD-05VDC-SL-C, 35,2 x 16,2 mm, pinos V G T, `relay_holes` = 2) | 1 |
| | divisor | resistências de 100 kΩ | 2 |
| Som | besouro | TDK **PS1240P02BT**: piezo passivo de 12,2 x 6,5 mm, ligado diretamente ao pino | 1 |
| | ou besouro «12085» | besouro magnético passivo de 12 x 8,5 mm, com transístor S8050 ou 2N2222, 1 kΩ e díodo 1N4148 | 1 |
| | ou amplificador e altifalante | amplificador I2S **MAX98357A** (Adafruit 3006) e altifalante de 28 mm, 8 Ω, 2 W | 1 + 1 |
| LED de estado | LED endereçável de 5 mm | **PL9823-F5** ou **APA106-F5** (com `rgb_led_order: RGB`) | 1 |
| Cartão de memória | micro-SD | 32 GB no máximo, formatado em FAT32 | 1 |

Duas armadilhas: os besouros eletromagnéticos passivos de 16 Ω (muitas vezes
marcados «12085») consomem demais para um pino, precisam de um transístor; e
não se deve usar uma bateria sem circuito de proteção.

## 4. Instalar o firmware

**Imagem pronta.** As versões trazem quatro imagens (`freenove-oled096`,
`freenove-oled091`, `xiao-oled096`, `xiao-oled091`), cada uma com ecrã, três
botões e besouro (mais o LED de estado e o cartão de memória na Freenove). O
que não estiver ligado é ignorado.

1. Ligue a placa por USB, abra <https://web.esphome.io> (Chrome ou Edge),
   *Connect*, *Install*, escolha `reef-colorimeter-<image>.factory.bin`.
2. Dê-lhe o seu Wi-Fi nessa página, ou salte: o aparelho abre então o seu
   ponto de acesso `reef-colorimeter-xxxxxx` e a sua página está em
   <http://192.168.4.1>.
3. O Home Assistant descobre-o; o painel do ESPHome propõe *adotá-lo* e
   escreve o YAML abaixo.

**O seu próprio YAML.** Copie [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
e mantenha as linhas do que ligou. Os pacotes das opções estão descritos em
§3. Cada um é um ficheiro curto e comentado de `esphome/packages/`: abra um
para ver o que a opção faz e para a alterar (melodias, durações das pressões,
cores do LED…).

## 5. Primeira configuração

Abra a página do aparelho: `http://<o seu endereço>/`.

**Posto** (uma vez). Ponha a placa branca do frasco na câmara. Tire uma foto,
e coloque nela o círculo do frasco, a zona branca e as pastilhas de referência
(as testemunhas cinzentas). O botão de exposição procura a definição da
câmara que põe a zona branca no nível certo e bloqueia-a para todas as fotos
seguintes. Guarde.
*Clear the exposure* esquece-a, para recomeçar.

**Calibração** (uma vez por teste; de novo cerca de uma vez por ano, ou quando
a luz mudou). Escolha o teste, meta a placa de calibração com o cartão do kit
e fotografe-a; ajuste a moldura ao cartão (as amostras são colocadas segundo
o catálogo, corrija se for preciso) e leia as cores; volte a pôr a placa do
frasco **vazia** e fotografe-a. Opcional: frascos de valor conhecido
substituem o cartão impresso.

**Definições.** O aquário do reeftank, o envio automático, os tempos de
reação, os lembretes, os sons. Os botões e o pequeno ecrã estão aí
reproduzidos, para os experimentar antes de ligar.

## 6. Utilização diária

### Temporizadores de reação

Cada teste tem o seu tempo de espera entre o último reagente e a leitura (do
catálogo; ponha o seu em *Definições*). Lance o temporizador de um teste
quando juntar o seu último reagente. Vários correm ao mesmo tempo:

> Preparo o iodo (20 min) e lanço o seu temporizador. Um minuto depois preparo
> o nitrato (9 min) e lanço o seu temporizador. Aos 10 min o aparelho apita:
> **NO3 pronto**. Vai primeiro para a câmara. Aos 20 min: **I pronto**.

Quando uma reação termina o aparelho apita, o LED pulsa a amarelo, o ecrã e o
cartão mostram o teste e selecionam-no. Se ficar por ler, lembra a cada minuto
(cinco vezes por omissão).

![Temporizadores](../img/page-timers.png)

### Medição e reconhecimento do teste

Escolha o teste, ou deixe **AUTO**: o frasco é lido em cada escala calibrada e
o aparelho fica com os testes a que a sua cor corresponde.

- Um só teste possível (o laranja do iodo): esse.
- Vários testes da mesma tonalidade (um roxo claro é nitrito **ou** nitrato):
  se só o frasco de um deles esperava o seu temporizador, é esse. Caso
  contrário o aparelho **pergunta**: lista os testes possíveis com o valor que
  cada um daria.
- Nenhuma escala corresponde: a mais próxima é indicada como erro e nada é
  enviado.

Cada resultado é `ok`, `warning` ou `error`; por omissão só se envia `ok`.

### Três salvaguardas

- **Câmara vazia.** Em cada calibração o aparelho memoriza o aspeto da placa
  sem frasco. Uma medição que encontra o mesmo responde «sem frasco» em vez de
  um valor (definição *Câmara vazia*, 0 para a desativar).
- **Reação terminada?** Com *Voltar a ler após* (30 s por exemplo) a cor é
  lida uma segunda vez: o valor é a segunda leitura, e uma cor que se mexeu
  entretanto transforma o resultado em `warning` («a cor ainda está a
  mudar»), que não é enviado. Desativado por omissão: torna a medição outro
  tanto mais longa.
- **Interruptor da gaveta** (opção de §3.1). Nenhuma medição com a gaveta
  aberta. Quando fecha sobre um frasco que esperava o seu temporizador, a
  medição arranca sozinha (*Medir ao fechar a gaveta*: nunca, quando um frasco
  está pronto, sempre).

### Cartão de memória

Com um cartão micro-SD (opção de §3.8) o aparelho guarda nele as fotos de
**cada calibração** (o cartão do kit, a placa vazia) com o seu ficheiro, e as
**últimas medições de cada teste** (20 por omissão) com a sua foto e todo o
pormenor da leitura. Veja-as no separador *Debug* da página, ou leia o cartão
num computador (`reef-colorimeter/measurements/<test>/`,
`.../calibrations/<test>/`). Sem cartão nada muda: a memória flash guarda o que
o aparelho precisa, e as 10 últimas medições de todos os testes.

### Ecrã e botões

| | 1 botão | 2 botões | 3 botões | botão rotativo |
|---|---|---|---|---|
| Teste seguinte | pressão curta | A curta | A curta | rodar |
| Teste anterior | | | A longa | rodar |
| Medir / confirmar | pressão longa (0,7 s) | B curta | B curta | carregar |
| Lançar / parar o temporizador do teste mostrado | pressão dupla | B longa | C | pressão longa |
| Voltar (abandonar uma pergunta, descartar um frasco pronto, voltar a AUTO) | 3 s | A longa | B longa | 3 s |

**Depois de um resultado**, quando o Home Assistant respondeu (um ou dois
segundos, veja
[Registo dos valores, doseamento assistido](#registo-dos-valores-doseamento-assistido)),
o ecrã acrescenta a tendência em relação ao valor anterior: `ppb -10 (60)` lê-se
«10 abaixo dos 60 da última vez». Quando uma bomba doseadora propõe outra
dose, a linha de baixo diz `OK: dose 2.1>2.5`. **OK** abre então a pergunta (a
bomba, a dose que tomaria); **OK outra vez aplica-a**. Qualquer outro botão,
ou dois minutos sem resposta, deixa a bomba como está: a proposta fica
pendente no Home Assistant. Sem nada a responder (`dose 2.1 confirmed`,
`suspect: test again`, ou nenhuma bomba nesse parâmetro), qualquer botão
confirma a leitura do resultado como antes.

LED de estado: apagado, nada a fazer; azul, a medir; amarelo a pulsar, um
frasco está pronto; roxo a pulsar, uma pergunta: que teste? ou aplicar esta
dose?; verde, laranja, vermelho: resultado `ok`, `warning`, `error`.

![Sequência dos ecrãs](../img/screen-flow.svg)

*A sequência dos ecrãs (com o botão rotativo; para os botões, ver a tabela acima).*

### O menu

A lista de testes termina em **MENU**; **OK** abre-o. No menu:

| | 1 botão | 2 botões | 3 botões | botão rotativo |
|---|---|---|---|---|
| Linha seguinte / anterior | toque curto | A curto | A curto / A longo | rodar |
| Abrir, fazer | toque longo (0,7 s) | B curto | B curto | premir |
| Subir um nível | toque duplo | B longo | C | premir longo |
| Sair do menu | 3 s | A longo | B longo | 3 s |

Fecha-se sozinho ao fim de um minuto sem botões.

Com o botão rotativo, as listas param na primeira e na última linha; com botões,
recomeçam.

![Mapa do menu](../img/menu-map.svg)

*As páginas do menu. A verde: atua e sai do menu. A laranja: atua e fica. A cinzento: só informação. `*`: com o pacote `sleep` ou `battery`. `< Back` sobe um nível.*

![Páginas do menu](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, depois os testes (agrupados por marca acima de 5)
├─ Timers         em curso (OK = cancelar), Start... para lançar um
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  idade da calibração, ! ao fim de um ano
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       versão, Restart
└─ Power off      sono profundo, após confirmação (sleep / battery)
```

*My tests* retira um teste dos botões e do menu sem mexer na sua calibração;
a página também o regula (*Settings*, coluna *On the device*). *Results >
Send waiting* envia de imediato os valores à espera do Home Assistant, *Dose
to confirm* reabre a pergunta da bomba. Uma calibração coloca as amostras
sobre uma foto: o menu indica apenas o endereço da página. *Sleep after* e
*Power off* só aparecem com o pacote `sleep` ou `battery`. Os textos do ecrã
estão em inglês.

## 7. Home Assistant

**Entidades**: último valor, último resultado, estado, temporizadores de
reação, valores em espera, botão *Medir*, câmara fotográfica da câmara, luz da
câmara (mais LED, bateria, voz, atualização do firmware com as suas opções).

Com o pacote `sleep` ou `battery`, o botão *Power off* põe o aparelho em
repouso de imediato, sem confirmação: os temporizadores em curso perdem-se.
Não faz nada durante uma medição. Em repouso, o aparelho não está na rede: só o
botão A (premir o botão rotativo) o acorda, não o Home Assistant.

Há também dois ajustes do pacote `sleep`: *Automatic sleep* (desligado: o
aparelho só entra em repouso a pedido) e *Sleep after*, de 1 a 120 minutos sem
atividade. Seguem o menu e a página.

O sensor *Status* passa a `sleeping` mesmo antes do repouso e mantém esse valor
até o aparelho acordar; um aparelho que desaparece sem adormecer (sem corrente) fica *indisponível*.

**Ações** (`esphome.<nome>_...`): `measure` (test: um id, `auto`, ou vazio
para o teste selecionado), `timer_start` (test, seconds: 0 = o tempo do
teste), `timer_cancel`, `choose`, `discard`, `send_waiting`, `power_off`, `dose_answer`
(advice: o id de uma dose proposta tal como o dá `get_state`; apply: true para
a definir na bomba, false para a deixar pendente), `get_state`.

**Eventos**: `esphome.reef_colorimeter_measurement` (test, parameter, value,
unit, status, time) e `esphome.reef_colorimeter_timer` (event: started /
finished / reminder, test, label, name).

### Cartão Lovelace

![Cartão](../img/card-timers.png)

Este botão abre o cartão no **Marketplace** do seu Home Assistant; depois,
*Instalar* e recarregue a página:

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Antes do Home Assistant 2026.11, o mesmo botão abre o HACS. O cartão é um
repositório personalizado: é preciso uma conta GitHub ligada ao Marketplace.

À mão: copie `dist/reef-colorimeter-card.js` para `config/www/`, acrescente
`/local/reef-colorimeter-card.js` como recurso do painel (módulo JavaScript).

O cartão encontra sozinho os colorímetros do Home Assistant: o nome, a página e
o sensor de estado. Se houver vários, mostra uma lista; para o fixar num deles,
escolha-o no editor do cartão, ou em YAML:

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # opcional
```

Mostra os temporizadores, lança a medição, pergunta quando dois testes têm a
mesma cor, e mostra o último resultado com a sua tendência e a dose que uma
bomba propõe a partir dele (*Aplicar* / *Agora não*, veja abaixo).

O botão ⏻, em cima, põe o aparelho em repouso após confirmação (pacote
`sleep` ou `battery`).

**Posto e calibração a partir do cartão.** O botão ◎ abre estes dois ecrãs da
página numa janela. Passam pelo Home Assistant: funciona em HTTPS e fora de
casa, sem pedir a palavra-passe da página.

![A dose proposta, no cartão](../img/card-dose.png)

### Registo dos valores, doseamento assistido

Cada valor é registado com `reeftank.water_test` (aquário, parâmetro, valor,
data da medição): indique o aquário no YAML (`aquarium:`) ou em
*Definições*. O sensor de química do reeftank é onde as outras integrações
leem o último teste.

**A resposta volta ao aparelho.** Na mesma chamada, o reeftank diz como o
valor se compara com o anterior, e pergunta às bombas doseadoras desse aquário
o que concluem dele: uma cabeça ReefDose (integração redsea) ou um canal
Reefdoser EVO (integração aquamedic), ou uma cabeça Chihiros (integração reeftank), em **doseamento assistido** nesse
parâmetro recalcula a sua dose com o novo valor. O ecrã, a página e o cartão
Lovelace mostram então:

- a **tendência**: quanto o valor se mexeu, para cima ou para baixo, e a
  partir de que valor (com a sua data na página);
- para cada bomba, a sua **dose atual e a que propõe** (por exemplo
  2,1 → 2,5 mL por dia), com uma nota quando a mudança foi limitada pelo
  próprio limite da bomba (20 % por omissão);
- ou **dose confirmada** quando a dose atual é a certa, ou **repetir o teste**
  quando o valor não bate com o que o histórico da bomba prevê: não se propõe
  nenhuma dose sobre um valor duvidoso.

![A dose proposta, na página](../img/page-dose.png)

**Sim ou não.** Nada é mudado numa bomba sem a sua resposta:

- **sim** (*Aplicar* na página ou no cartão, OK duas vezes no aparelho): a
  dose é definida na bomba através de `reeftank.dose_apply`, e o aparelho diz
  se a bomba a aceitou;
- **não** (*Agora não*, qualquer outro botão, ou nenhuma resposta): nada é
  enviado. A proposta fica pendente no Home Assistant, onde o próprio botão da
  bomba *Aplicar a dose proposta* continua a funcionar, e *Aplicar mesmo
  assim* fica na página e no cartão até à medição seguinte desse parâmetro.

Uma proposta que já não é a atual (um teste mais recente registado entretanto,
outra dose definida na bomba) é recusada ao ser aceite: nada é aplicado e o
aparelho di-lo. Volte a medir, ou veja a bomba no Home Assistant.

O que é preciso: as integrações reeftank, redsea e aquamedic numa versão que
tenha o conselho de dose (`reeftank.dose_advice` em *Ferramentas de
programador > Ações*); a bomba colocada no aquário do reeftank, em
*doseamento assistido* no parâmetro, com a sua concentração e o volume de água
conhecidos; e, como para registar os valores, o aparelho autorizado a executar
ações do Home Assistant (uma opção do aparelho na integração ESPHome). Com um
reeftank mais antigo o valor continua a ser registado, sem tendência do Home
Assistant nem dose.

Sem Home Assistant, o aparelho compara com o último valor que ele próprio
guardou para esse parâmetro (a página indica-o); os valores esperam e são
enviados ao voltar a ligar, e a dose é então pedida para o último.

Para qualquer outro destino, uma automação sobre o evento
`esphome.reef_colorimeter_measurement` chama a ação que quiser (por exemplo
`redsea.record_measurement`). No YAML, o acionador `on_dose` do componente
indica o que uma bomba respondeu e o que aconteceu a uma proposta (um bipe,
uma frase falada: veja `esphome/README.md`).

### Voz

Com o pacote `speaker` o aparelho é um leitor multimédia do Home Assistant. O
blueprint `homeassistant/reef_colorimeter_voice.yaml` diz a frase que escolher
(«O iodo está pronto para a medição») no fim de cada temporizador, com
qualquer síntese de voz, em qualquer altifalante: o do aparelho, ou uma coluna
inteligente da sala se o aparelho só tiver um besouro.

Sem Home Assistant, os pacotes `voice-fr` e `voice-en` fazem o mesmo com frases
guardadas no firmware («Nitrate is ready for the measurement»), uma por
parâmetro habitual. A voz é um sintetizador livre, bastante mecânico:
`tools/make_voice.py` volta a gerá-las, e os ficheiros de `esphome/voice/`
podem ser substituídos pelos seus.

### MQTT

O pacote `mqtt` publica também os resultados (`<nome>/measurement`) e os
temporizadores (`<nome>/timer`).

## 8. Limites conhecidos

- Nunca experimentado em hardware: a ordem das cores do descodificador JPEG
  (*Trocar vermelho e azul* nas Definições se as cores lidas estiverem
  erradas), a exposição bloqueada, os tempos dos botões, o som e o
  amplificador I2S estão por validar. O pacote `speaker` e as outras opções de
  `test-all-options` foram validados pelo ESPHome, não compilados.
- As zonas das escalas e os tempos de reação do catálogo (iodo 20 min,
  nitrato 9 min) estão marcados como «não verificados»; o nitrito não tem
  tempo no catálogo: ponha o seu.
- O limiar da câmara vazia, o cartão de memória, o interruptor da gaveta e a
  voz gravada também ainda não viram hardware.
- Os alojamentos do interruptor reed, do íman e da placa do carregador estão
  desenhados segundo as medidas habituais destas peças, sem as ter na mão:
  meça as suas antes de imprimir.
- O suporte da placa segue as medidas tiradas numa placa Freenove; as da
  câmara (altura da sua base quadrada, diâmetro da sua parte redonda) foram
  lidas em fotos. Ainda não foi impresso: conte com ajustá-lo depois de um
  primeiro ensaio.
- Tendência e dose proposta: verificadas com o código real das três
  integrações num Home Assistant de teste (um valor registado, a cabeça
  ReefDose e o canal Reefdoser a responder, a dose definida numa bomba
  simulada) e com o aparelho simulado para a página e o cartão; o lado do
  firmware compila mas nunca falou com um Home Assistant real, e nunca foi
  definida assim uma dose numa bomba real. Verifique as primeiras na bomba.
- A página não tem palavra-passe por omissão (`username` / `password` sob
  `reef_colorimeter:`). Qualquer pessoa que a consiga abrir pode aceitar uma
  dose proposta.

## 9. Desenvolvimento

```
make -C test/host                    # colour reading, timers, buttons, simulated chamber
python3 tools/mock_device.py         # pretend device: the page on http://127.0.0.1:8765
python3 test/page/test_page.py       # the page in a browser (Playwright)
python3 test/page/test_card.py       # the Lovelace card, same
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # the assembly and use video (with Home Assistant and assisted dosing), one file per language (after freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
