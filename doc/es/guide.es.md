[← Volver a la página principal](README.es.md)

[<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/>](../en/guide.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/>](../fr/guide.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/>](../de/guide.de.md) <img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/>](../it/guide.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/>](../nl/guide.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/>](../pl/guide.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>](../pt/guide.pt.md)

# Colorímetro de arrecife: montaje, configuración y uso

> Traducida de la [guía en inglés](../en/guide.md); en caso de diferencia,
> vale esta.

El colorímetro lee los tests colorimétricos del agua (nitrato, nitrito,
yodo…) en lugar del ojo: el vial está en una cámara cerrada, siempre bajo la
misma luz, una cámara lo fotografía y compara su color con la escala del kit,
fotografiada una sola vez.

> **Estado.** El firmware compila para las dos placas y su lógica se prueba en
> un ordenador con una cámara simulada, pero **todavía nada ha funcionado en
> una placa real**, y no se ha impreso ninguna pieza. Vea *Límites conocidos*.

![Montaje y uso del colorímetro, 2 minutos](../img/video-en.webp)

**Vídeo (2 min, subtítulos en inglés):** la cámara montada pieza a pieza, tres
viales leídos, y luego Home Assistant y la dosificación asistida. También
[con subtítulos en francés](../img/video-fr.webp).

## 1. Tres maneras de usarlo

El mismo firmware hace las tres, a la vez:

| | Qué hace falta | Cómo |
|---|---|---|
| **Solo** | una pantalla y de 1 a 3 botones | elegir el test, lanzar temporizadores y medir con los botones, leer el valor en la pantalla |
| **Portátil** | un teléfono | el aparato abre su propio Wi-Fi y sirve su página: todo desde el navegador, sin Home Assistant, sin red |
| **Home Assistant** | la integración ESPHome | entidades, acciones, tarjeta Lovelace; valores registrados en reeftank |

En los tres casos los valores van a Home Assistant en cuanto se puede llegar
a él; si no, esperan en el aparato (hasta 50) y salen cuando vuelve, con su
fecha. Sin red el aparato no tiene reloj: la página le da la hora del teléfono
cuando se abre, y los valores anteriores se fechan por su antigüedad mientras
el aparato no se reinicie.

## 2. El montaje mínimo

Lo que hace falta para medir, y nada más: la cámara impresa, una placa con
cámara y una iluminación. Sin pantalla ni botones, todo se hace desde la página
del aparato (teléfono u ordenador) o desde Home Assistant. Todo lo demás es una
opción, que se añade cuando se quiera (§3). Las referencias de todas las piezas
están reunidas en §3.10.

| | Qué hace falta |
|---|---|
| Placa | una **Freenove ESP32-S3-WROOM CAM** o una **Seeed XIAO ESP32S3 Sense**, alimentada por su cable USB |
| Luz | 20 cm de **tira LED COB blanca de 5 V**, CRI 90 o más, 4000 a 5000 K, 8 mm de ancho, a cortar en cuatro trozos de 5 cm; un MOSFET de nivel lógico para conmutarla (IRLZ44N, o un módulo doble AOD4184); dos resistencias, 220 Ω y 10 kΩ |
| Piezas impresas | la campana `01`, el cajón `02`, la placa del vial `03`, la placa de calibración de cada marca de kit (`04` Red Sea, `05` Colombo), el difusor `06`, el sombrero `07`, el soporte de placa `08` y su brida `12` |
| Pequeño material | dos cuadrados de 20 mm de cartulina gris mate (los testigos de la placa del vial), cola, dos tornillos autorroscantes M3 x 8 (la brida), dos trozos de filamento de 1,75 mm (los pasadores del soporte) |

**Montaje.** La campana se apoya en la mesa, el difusor encima, el sombrero
arriba, con la luz pegada dentro de su marco. La placa va en su soporte,
pegado en la tapa (abajo). El cajón entra por delante con una placa blanca.
Impresión, detalles y medidas a ajustar: [`cad/README.md`](../../cad/README.md).

**El soporte de placa** (piezas `08` y `12`, para la placa Freenove).

![El soporte de placa](../img/board-holder.png)

*A la izquierda, el soporte en la tapa; a la derecha, la placa colocada.
1 ganchos de la antena, 2 alojamiento y asiento de la cámara, 3 caras donde
se apoyan el blindaje y los conectores USB, 4 topes delanteros, 5 topes
traseros, 6 columnas de la brida, 7 pasadores, 8 brida.*

![El soporte de placa, cortado a lo largo de la placa](../img/board-holder-section.png)

*Corte a lo largo de la placa, antena a la izquierda. 1 gancho, 2 cámara en su
asiento, 3 objetivo en el agujero de la tapa, 4 blindaje del módulo en su
cara, 5 conector USB en su cara, 6 labio de la brida sobre el dorso de la
placa, 7 pasador. El gran rectángulo verde del fondo es una fila de pines.*

La placa va **cámara abajo, pines arriba**, conectores USB hacia atrás. El
blindaje de su módulo y sus dos conectores USB se apoyan en dos caras del
soporte; las soldaduras de los pines no tocan nada. La cámara, suelta al
extremo de su cable plano, baja a un alojamiento cuyo fondo es su asiento: ese
alojamiento, no la placa, pone el objetivo en el eje.

1. **Pegar el soporte.** Su contorno está grabado en la tapa, y dos agujeros
   ciegos de 2 mm coinciden allí con los del soporte: meta dos trozos de
   filamento de 1,75 mm, de 6 mm de largo, que mantienen el soporte en su
   sitio mientras fragua la cola. El alojamiento de la cámara queda sobre el
   agujero de la tapa.
2. **Sujetar la placa inclinada**, el extremo USB levantado unos 30 grados, y
   deslizarla a lo largo hasta que la antena quede bajo los dos ganchos.
3. **Bajar la placa.** La cámara entra en su alojamiento por el lado de los
   conectores USB (el alojamiento es 1,8 mm más largo por ese lado para ello) y
   la placa cae entre sus cuatro topes. Si la cámara, colgando de su cable, no
   entra sola, guíela por el lado del soporte, que está abierto. La tarjeta de
   memoria puede quedarse en su ranura.
4. **Atornillar la brida** en sus dos columnas, su labio sobre el dorso de la
   placa, entre las dos filas de pines: dos tornillos M3 x 8, con suavidad. El
   labio toca la placa antes de que los pies toquen las columnas: los
   tornillos sujetan la placa.

Para sacar la placa: los dos tornillos, la brida, y luego levantar el extremo
USB; los cables pueden quedarse enchufados. Los conectores USB quedan libres
bajo la brida, y la muesca de la bandeja deja llegar un cable a cualquiera de
los dos.

Los botones BOOT y RST de la placa, y sus LED, quedan debajo, fuera de
alcance. Grabe la placa antes de montarla, o por el conector marcado
`USB-UART` en el dorso de la placa (legible con la placa en su sitio), que
debería ponerla en modo de grabación por sí solo; las actualizaciones
siguientes van por Wi-Fi.

> **Dos medidas a comprobar antes de imprimir.** La altura de la base
> cuadrada de la cámara (`cam_sq_h`, 2,5 mm, estimada en una foto): el asiento
> está 0,3 mm más bajo; con una base más alta la placa se apoyaría en la
> cámara, con una más baja la cámara tendría holgura. Y la altura del blindaje
> y de los conectores USB sobre la placa (`comp_h`, 3,2 mm): ponga la placa
> plana sobre una mesa, la cámara aparte; los dos deben tocarla a la vez.

Suelta, la cámara queda sujeta por su alojamiento en tres lados y por el
blindaje por encima; hacia los conectores USB le quedan 1,8 mm. Un trozo de
cinta fina de doble cara entre ella y el blindaje quita esa holgura: péguela
en el primer montaje, con la cámara en su alojamiento, para que quede en el
sitio correcto.

La XIAO todavía no tiene soporte.

**Luz.** Cuatro trozos de tira de 5 cm, cortados por las marcas, uno en el
centro de cada pared interior del marco del sombrero, unidos en paralelo: los
`+` juntos, los `-` juntos. No hace falta dar la vuelta a todo el marco: con
una tira de 8 W por metro, cuatro trozos consumen unos 0,3 A, el perímetro
entero 0,8 A (mire la potencia por metro de la suya).

Nada de LED RGB direccionables (WS2812, «NeoPixel») para esta luz. Su blanco
está hecho de tres bandas estrechas, roja, verde y azul: el vial y la escala
impresa, hechos para parecerse bajo una luz blanca continua, ya no se comparan
tan bien. Y su atenuación trocea la luz, lo que deja bandas en las fotos.

**Cableado.**

1. El `+` de los trozos a 5 V.
2. El `-` de los trozos al drenador del MOSFET; la fuente del MOSFET a GND, la
   misma GND que la placa.
3. La puerta del MOSFET al pin de la luz (GPIO14 en la Freenove, GPIO1 / D0 en
   la XIAO) a través de la resistencia de 220 Ω, y la de 10 kΩ entre la puerta
   y GND: mantiene la luz apagada mientras arranca la placa.

Un módulo de relé de 5 V en lugar del MOSFET también funciona (paquete
`light-relay`, §3.5); y la placa de alimentación de `pcb/` tiene su propio
MOSFET.

Evite los módulos «IRF520»: ese MOSFET está hecho para 10 V en su puerta, con
los 3,3 V de la placa conduce mal. Deje la luz al 100 %: atenuado, un LED
parpadea y deja bandas en las fotos.

**Firmware.** Una imagen lista (§4), o un YAML de cuatro paquetes:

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

**Lo que se obtiene.** La página del aparato lo hace todo: puesta a punto del
puesto, calibración, temporizadores, medida, historial (§5 y §6). Home
Assistant recibe los valores, con sus entidades y su tarjeta Lovelace (§7). Lo
que falta sin opciones: prescindir del teléfono (pantalla y botones), oír el
final de un temporizador (sonido), salir del enchufe (batería).

## 3. Opciones

Cada opción se añade por separado: un paquete ESPHome (una línea en el YAML),
unos cables y, para las que se ven, una pieza o una opción del modelo CAD.

| Opción | Qué aporta | Piezas | Paquete ESPHome | CAD |
|---|---|---|---|---|
| [Interruptor del cajón](#31-interruptor-del-cajón-está-cerrado-el-cajón) | ninguna medida con el cajón abierto; la medida arranca al cerrarlo | un interruptor reed y un imán | `sled-switch` | alojamientos en la campana y el cajón (`sled_switch`) |
| [Pantalla](#33-pantalla) | leer el test y el valor en el aparato | OLED I2C de 0,96", 0,91" o 1,3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | bandeja `09` y panel `10` (`deck_screen`) |
| [Botones](#34-botones) | elegir el test, lanzar temporizadores y medir sin teléfono | de 1 a 3 pulsadores, o un mando giratorio | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | panel `10` (`deck_buttons`) |
| [Batería](#35-batería-y-carga) | sin enchufe | LiPo 1S, cargador, elevador de 5 V | `battery` | soporte `11` y toma de carga (`deck_battery`) |
| [Sonido](#36-sonido-pitido-o-voz) | oír el final de un temporizador | zumbador pasivo, o amplificador I2S y altavoz | `buzzer`, `speaker`, `voice-fr`, `voice-en` | bandeja `09` (`deck_sound`) |
| [LED de estado](#37-led-de-estado) | el estado de un vistazo | un LED RGB direccionable | `led-rgb` | panel `10` (`deck_leds`) |
| [Tarjeta de memoria](#38-tarjeta-de-memoria) | guardar las fotos de calibración y las últimas medidas | una tarjeta micro-SD | `sd-card-freenove`, `sd-card-xiao` | |

Las opciones del modelo CAD (`sled_switch`, `deck_...`) se eligen al ejecutar
el script que genera las piezas, vea [`cad/README.md`](../../cad/README.md).
Los archivos del repositorio son los de los valores por defecto: interruptor
del cajón, pantalla de 0,96", tres botones, un LED, zumbador, batería.

### 3.1 Interruptor del cajón: ¿está cerrado el cajón?

Un interruptor indica si el cajón está metido hasta el fondo. Con el cajón
abierto la medida se rechaza; cuando se cierra sobre un vial que esperaba su
temporizador, la medida arranca sola (ajuste *Medir al cerrar el cajón*:
nunca, cuando un vial está listo, siempre).

![Interruptor del cajón](../img/sled-switch.png)

*El aparato visto desde atrás y desde abajo. 1: el interruptor reed en su
alojamiento. 2: la ranura de sus cables. 3: el imán bajo el fondo del cajón.*

**Piezas**: un interruptor reed de vidrio de 2 x 14 mm, normalmente abierto,
de sensibilidad 10-15 AT: la pieza habitual es el MKA-14103, vendido en lotes;
de Littelfuse, el FLEX-14-10-15, de patas más flexibles. Un imán de neodimio
en disco de 10 x 2 mm; dos cables finos.

**Montaje.**

1. Pegue el imán en el alojamiento redondo bajo el fondo del cajón, en su
   borde trasero. No debe sobresalir: el cajón se desliza sobre la mesa.
2. El interruptor reed va en el alojamiento de la pared trasera de la campana.
   El alojamiento está abierto hacia fuera y cerrado del lado de la cámara: la
   pared sigue siendo estanca a la luz. Corte las patas a 3 mm y suelde un
   cable a cada una: el vidrio va en el centro del alojamiento, lo que deja ese
   espacio en cada extremo. El cable de la pata inferior vuelve a subir por
   encima del vidrio. No doble nunca una pata justo en el vidrio (sujétela con
   unos alicates entre el vidrio y el doblez): el vidrio se raja.
3. Los dos cables suben por la ranura, por la campana y luego por el sombrero,
   pasan bajo la falda de la bandeja y llegan a la tapa. Una cinta negra por
   encima los sujeta.
4. Un cable al pin del interruptor, el otro a GND.

**Antes de pegar**, compruebe con un multímetro (continuidad) que el
interruptor se cierra con el cajón metido y se abre en cuanto se saca uno o
dos centímetros. Si no se cierra, empuje el interruptor reed hasta el fondo de
su alojamiento, o use un imán más grande (`mag_d`).

El interruptor indica que el cajón está metido, no que esté cerrado al
milímetro: según el cálculo se cierra unos milímetros antes del tope. Si se
queda cerrado demasiado lejos, un interruptor reed menos sensible (15-20 AT)
reduce ese margen.

**Pin**: por defecto el pin del botón C (GPIO42 en la Freenove, GPIO4 en la
XIAO), así que dos botones como máximo con el interruptor. Dele otro pin libre
con `sled_pin`. No GPIO0: un interruptor cerrado al encender impediría que la
placa arrancase.

**CAD**: `sled_switch` = 1 (por defecto) talla el alojamiento del interruptor
reed, la ranura y el alojamiento del imán; 0 deja la campana y el cajón lisos.
Las medidas siguen sus piezas: `reed_l`, `reed_w`, `reed_depth` para el
interruptor reed, `mag_d`, `mag_t` para el imán, `sw_off` para desplazar el
conjunto a lo largo de la pared. Un microinterruptor también vale para el
firmware, pero no hay nada dibujado para él.

> La posición del imán respecto al interruptor reed está calculada (el imán
> está 7 mm por delante del interruptor reed y 3,5 mm por debajo del fondo de
> su alojamiento), no probada: de ahí la comprobación con el multímetro. Un
> imán de 8 x 2 mm está más cerca del límite.

### 3.2 La bandeja superior

La pantalla, los botones, el LED y el sonido se montan en la **bandeja**
(`09`), una tapa que se apoya en la tapa por encima de la electrónica, y en su
**panel** (`10`), atornillado encima. La bandeja también esconde la batería.
Sin ella la placa simplemente se queda en su soporte, al aire.

![Bandeja superior, despiece](../img/top-deck-exploded.png)

Nada que pegar: la bandeja se sujeta por su falda alrededor del sombrero, el
panel con cuatro tornillos autorroscantes M3 x 8. Todo se cablea en el panel,
plano sobre la mesa, antes de atornillarlo. Dieciséis paneles están listos
para imprimir en `cad/exports/stl/panels/`: cada pantalla (ninguna, 0,96",
0,91", 1,3") con 0 a 3 botones. Mida su módulo de pantalla antes de imprimir:
las placas de estas pequeñas pantallas cambian de un fabricante a otro.
Otros cuatro llevan el mando en lugar de los botones (`panel_*_knob.stl`).

### 3.3 Pantalla

Una pequeña pantalla OLED I2C muestra el test elegido, los temporizadores y el
valor.

![Pantalla de 0,96"](../img/screen-096.png)

| Módulo | Paquete | CAD |
|---|---|---|
| 0,96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0,91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1,3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Cableado**: VCC a 3V3, GND, SDA y SCL (GPIO21 / GPIO47 en la Freenove,
GPIO5 / GPIO6 en la XIAO).

**CAD**: la placa de la pantalla de 0,96" se atornilla bajo la ventana por sus
cuatro agujeros (a 20 x 22 mm) sobre cuatro postes de la altura de su cristal,
con tornillos autorroscantes M2 x 4: el cristal queda contra el panel. Las
otras pantallas se alojan en un pequeño marco bajo la ventana, dos gotas de
cola las sujetan.

### 3.4 Botones

Uno, dos o tres botones, o un mando giratorio, para hacerlo todo sin teléfono:
elegir el test, lanzar un temporizador, medir. Lo que hace cada pulsación está
en §6.

**Piezas**: pulsadores cableados entre su pin y GND (el pull-up es interno).
Los interruptores de teclado mecánico (tipo Cherry MX) son una buena elección:
encajan en el panel y llevan una tecla. Los pulsadores redondos de panel de
12 mm también valen (`deck_button_type` = 2). El mando es un codificador
rotativo con pulsador (EC11, KY-040), en lugar de los botones.

**El mando en el panel** (`deck_button_type` = 3, por defecto): su casquillo
pasa por un agujero de 7,4 mm y su tuerca lo aprieta desde arriba. Debajo, un
anillo poco profundo recibe su pequeño tetón antigiro, gire como gire
(`enc_lug_r`, a 6 mm del eje: compruébelo en el suyo, o corte el tetón y ponga
`enc_lug_depth` = 0). Su cuerpo baja 12 mm bajo el panel, sin tocar nada en la
bandeja.

![Panel con la pantalla y el mando, visto desde abajo](../img/panel-knob.png)

*Visto desde abajo. 1 postes de la placa de la pantalla, 2 placa de la
pantalla, 3 mando, 4 anillo de su tetón alrededor del agujero del casquillo.*

**Cablear el mando.** Un EC11 desnudo tiene tres pines en un lado y dos en el
otro. De los tres, el del centro (C) va a GND y los otros dos (A, B) a los
pines de la tabla; los dos pines del otro lado son el pulsador, uno a GND y
otro al pin del botón A. No hace falta resistencia, los pull-up son internos.
En un módulo KY-040: `CLK` es A, `DT` es B, `SW` el pulsador, `GND` a GND, y
`+` a 3,3 V, nunca a 5 V (sus resistencias pull-up pondrían 5 V en los pines
del ESP32); `+` también puede quedar sin conectar.

Un clic debe avanzar un test. Si un clic se salta un test o no hace nada una
vez de cada dos, ajuste `encoder_resolution`: `"1"` (por defecto) para el EC11
habitual de 20 clics y 20 pulsos por vuelta y para el KY-040, `"2"` para el
EC11 de 30 clics y 15 pulsos. Si la lista va al revés, intercambie los cables
A y B (o `encoder_a_pin` y `encoder_b_pin`).

| | Freenove | XIAO | Paquete |
|---|---|---|---|
| Botón A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Mando A / B (su pulsador es el botón A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

Para una primera prueba con la Freenove sin soldar, placa sobre la mesa:
`button_a_pin: GPIO0` (el botón BOOT de la placa) con `buttons-1`. Una vez la
placa en su soporte, ese botón queda debajo.

Un teclado de macros USB de tres teclas no sirve: es un teclado USB, y el
firmware no tiene host de teclado USB. Tres interruptores de teclado
cableados a GPIO dan la misma sensación.

**CAD**: `deck_buttons` (0 a 3) y `deck_button_type`.

### 3.5 Batería y carga

Con batería, el aparato va a cualquier sitio. El paquete `battery` da el nivel
de la batería e incluye el sueño profundo (paquete `sleep`): el aparato se
duerme tras cinco minutos sin actividad (`sleep_after`, se cambia en el menú,
*Settings > Sleep after*, o en la página), cuando se elige *Power off* en el
menú y cuando la batería está vacía (`battery_empty`, 3,35 V). El botón A (la
pulsación del mando giratorio) lo despierta, así que hace falta al menos un
botón o el mando, en un pin RTC (GPIO0 a GPIO21). Por sí solo nunca se duerme
durante una medida, un temporizador, un vial que espera, una pregunta en la
pantalla o con el menú abierto. *Power off* lo duerme de todos modos, tras
confirmar: los temporizadores en curso se pierden, como en cada reinicio. El
paquete `sleep` solo da el sueño profundo sin el nivel de la batería.

Dormido, el ESP32-S3 consume unos diez µA y la pantalla está apagada, pero lo
que sigue alimentado sigue consumiendo: el LED de alimentación de la placa, el
de un módulo de relé, el elevador, el regulador de la pantalla (unos pocos mA
en total). Para un aparato guardado durante semanas, corte la batería con un
interruptor.

![Bajo la bandeja](../img/top-deck-inside.png)

*La bandeja abierta: la batería en su bandeja, el cargador detrás, su toma
USB-C en la pared trasera, el elevador delante de la placa de la cámara, el
relé a la derecha.*

**La batería**: una LiPo plana de una celda (3,7 V). El soporte está hecho
para una 103450 (52 x 35 x 10 mm, unos 2000 mAh); `batt_l` y `batt_w` lo
adaptan a otra.

**Con la placa Freenove**, que no tiene cargador, hacen falta dos módulos:

- un **cargador TP4056 USB-C, con protección** (28 x 17,5 mm);
- un **elevador de 5 V**: un MT3608, o un elevador de salida fija de 5 V de al
  menos 1 A.

Cableado:

1. la batería en `B+` y `B-` del cargador;
2. `OUT+` y `OUT-` del cargador a la entrada del elevador;
3. la salida del elevador a `5V` y `GND` de la placa, y a la tira LED;
4. para el nivel: dos resistencias de 100 kΩ en serie entre `B+` y GND, su
   punto medio en GPIO2.

> **Ajuste el MT3608 antes de conectar la placa.** Su salida es regulable y
> puede llegar a 28 V: gire su tornillo con un multímetro en la salida hasta
> leer 5,0 a 5,1 V, y solo entonces conecte. Un elevador de salida fija no
> necesita ajuste.

A evitar: los módulos «power bank» con el chip IP5306. Cortan su salida cuando
se consumen menos de 50 mA durante unos treinta segundos: en reposo, el
aparato perdería su alimentación y el botón A ya no lo despertaría.

**Dónde va cada cosa.** Con la Freenove, cada módulo tiene su propia pieza
pegada en la tapa, dentro de un contorno grabado, y una canaleta los une
(`deck_power` = 1, por defecto):

![La alimentación en la tapa, vista desde arriba](../img/power-layout.png)

*Visto desde arriba, sin la bandeja. 1 toma USB-C (la del cargador),
2 cargador, 3 batería, 4 elevador, 5 relé de la luz, 6 canaleta, 7 agujero de
los cables de la tira LED, 8 placa de la cámara. Naranja: lado batería
(3,7 V); rojo: 5 V; amarillo: tira LED; azul discontinuo: señal del relé. Cada
color es un par de cables (`+` y GND), salvo la señal.*

![Lo mismo en perspectiva](../img/power-modules.png)

- **Toma USB-C**: la del propio cargador. Sobresale un poco de la cara
  trasera del sombrero, en una muesca de la bandeja abierta por abajo: la
  bandeja se quita sin tocarla. Todo se alimenta y se carga por ella.
  (`usbc_panel` = 1 devuelve una toma de panel en una pieza propia, `13`,
  cableada a `IN+` / `IN-` del cargador.)
- **Cargador**: en su alojamiento detrás de la batería, con la toma hacia
  atrás.
- **Elevador MT3608** (`14`, 30 x 17,5 mm): en un marco delante de la placa de
  la cámara, bajo el panel. Su entrada (`VIN`, el extremo de su propia toma
  USB-C, que no se usa) a la izquierda, hacia el cargador; su salida a la
  derecha; su potenciómetro hacia atrás.
- **Relé** (`15`): a la derecha de la placa de la cámara, pines `S + -` hacia
  delante, borne de tornillo hacia atrás. Para una placa con un agujero en cada
  esquina (relé JQC3F, `relay_holes` = 4): cuatro postes con un tetón en cada
  agujero; una gota de cola caliente la sujeta del todo. Sus medidas vienen de
  una foto (26 x 34 mm, agujeros a 3 mm de los bordes): **mida la placa** antes
  de imprimir la pieza `15` (`relay_w`, `relay_l`, `relay_hole_edge`). La placa
  estrecha con optoacoplador y dos agujeros es `relay_holes` = 2.
- **Canaleta** (`16`): una sola pieza, de detrás de la batería al elevador y
  luego al relé. Unas pestañas retienen los cables; salen por encima de la
  pared donde haga falta.
- **Cables de la tira LED**: suben por un agujero de 6 mm en la tapa, justo
  detrás del borne del relé (`led_cable` = 1), en lugar de salir por detrás
  del sombrero.
- **Zumbador**: en su anillo bajo la bandeja, a 20 mm del borde derecho: queda
  3 mm por encima del relé.

**Cableado** (los colores del dibujo):

1. nada que cablear para el USB: la toma del cargador es la toma del aparato;
2. batería a `B+` / `B-`;
3. `OUT+` / `OUT-` del cargador a `VIN+` / `VIN-` del elevador, por la
   canaleta;
4. `OUT+` / `OUT-` del elevador (ajustado a 5,0-5,1 V antes de conectar nada)
   a `5V` y `GND` de la placa, por la canaleta (estos dos pines están al final
   de la fila izquierda, lado USB); y a `+` / `-` del relé, y a su contacto
   `COM`;
5. contacto `NO` del relé al `+` de la tira; el `-` de la tira a GND;
6. `S` del relé al pin de la luz (GPIO14 en la Freenove);
7. divisor de la batería en GPIO2, como arriba.

> **Con una toma de panel** (`usbc_panel` = 1), si no pasa nada con un
> cargador USB-C y un cable C-C, a la toma le faltan las resistencias que
> anuncian un aparato al cargador: use un cable A-C, que siempre funciona.

**Relé en lugar del MOSFET.** Un relé solo hace encendido y apagado, y hace
clic en cada foto; su bobina consume unos 70 mA mientras la luz está
encendida. En el YAML, el paquete `light-relay` sustituye a `light`. La
mayoría de estos módulos se activan cuando su entrada está en alto; si el suyo
se activa en bajo, ponga `light_relay_inverted: "true"` y compruebe que se
suelta con el pin a 3,3 V: algunos módulos de 5 V se quedan activados, y
entonces necesitan un transistor.

**Un zumbador de 12 x 8,5 mm** es muy probablemente un zumbador magnético
pasivo «12085» de 16 ohmios: necesita un transistor (un S8050 o un 2N2222,
1 kohmio en la base, un diodo 1N4148 en paralelo con el zumbador), no el pin
directamente.

**La placa principal** (`deck_power` = 2) reúne todo en una sola placa de
100 x 100 mm, en [`pcb/`](../../pcb/README.md): cargador, elevador, corte de
alimentación (casi ningún consumo apagada), luz, zumbador, y también la
pantalla y el mando giratorio, justo debajo del panel. Todo se suelda con
soldador; el cargador y el elevador siguen siendo los módulos USB-C TP4056 y
MT3608, soldados sobre pines. La placa de la cámara se enchufa por debajo, y
el conjunto se atornilla sobre seis columnas (`17`). Solo se cablean la batería
y la tira LED, cada una en su conector. Ajuste el elevador a 5,2 V antes de
soldarlo y compruebe la polaridad del conector de la batería.

[**Lista de componentes**](parts.es.md)

![La placa principal en la caja](../img/power-board-case.png)

Firmware: `main-board` sustituye a `battery`, `sleep`, `power-latch` y `light`
(quítelos, y también `light-relay`). El nivel de la batería aparece arriba a la
derecha de la pantalla, en *Settings > System*, en Home Assistant y en la
tarjeta; con `led-rgb`, el LED lo indica al arrancar (verde, naranja, rojo,
blanco con USB) y luego parpadea en rojo cuando está casi vacía. Es una
estimación. Imprima `09`, `10`, `11` y `17` desde
`cad/exports/power-board/`; un sombrero ya impreso puede quedarse, solo cambian
sus marcas grabadas. Los archivos Gerber y la lista de componentes están
listos, pero todavía no se ha fabricado ninguna placa: vea
[`pcb/README.md`](../../pcb/README.md).

**Con la XIAO**, ningún módulo: la placa tiene su propio cargador. La batería
se suelda en las pastillas `BAT+` y `BAT-` bajo la placa y se carga por la
toma USB-C de la placa, despacio (unos 100 mA: unas veinte horas para
2000 mAh; basta una batería de 500 a 1000 mAh). Pero con batería la XIAO ya no
da 5 V: la luz necesita su propio elevador de 5 V, entre `BAT+` y el `+` de la
tira (ajustado antes, como arriba). El divisor sigue haciendo falta para el
nivel, en GPIO9 (D10); con la tarjeta de memoria ese pin está ocupado: dé otro
con `battery_pin`.

Sin el divisor el nivel mostrado no significa nada, pero el reposo funciona.

**CAD**: `deck_battery` = 1 (por defecto) da el soporte de la batería, el
alojamiento de la placa del cargador (`chg_board_l`, `chg_board_w`) y la
muesca de su toma en la parte trasera de la bandeja; 2 da solo el soporte,
para la XIAO; 0 nada. El soporte (`11`) se pega en la tapa, dentro de su
contorno grabado. La placa del cargador se desliza detrás de la batería, con
la toma hacia atrás; los cables de la batería pasan por el hueco de la pared
entre ambos, los cables hacia la placa por encima de la pared derecha del
alojamiento, más baja ahí. El elevador se fija al lado con cinta de doble
cara. No hay interruptor general.

### 3.6 Sonido: pitido o voz

- **Zumbador pasivo** (piezo sin oscilador), paquete `buzzer`: pita al final
  de un temporizador, para los recordatorios y con cada resultado. GPIO3 en la
  Freenove, GPIO43 (D6) en la XIAO.
- **Altavoz**, paquete `speaker`, en lugar del zumbador: un amplificador I2S
  MAX98357A y un pequeño altavoz (4 u 8 ohmios, 28 mm). El aparato se
  convierte en un reproductor multimedia de Home Assistant, que puede hacerle
  decir «El yodo está listo para la medida» (§7).
- **Voz sin Home Assistant**, paquetes `voice-fr` y `voice-en`: el mismo
  altavoz, con frases guardadas en el firmware.

Zumbador o altavoz: uno u otro. En la Freenove el amplificador usa los pines
de la ranura de la tarjeta de memoria: altavoz **o** tarjeta.

**CAD**: `deck_sound` = 1 (zumbador de 12 mm) o 2 (altavoz de 28 mm): un
anillo bajo la parte superior de la bandeja, detrás de unos agujeros.

### 3.7 LED de estado

Un LED RGB direccionable indica el estado a distancia (los colores están en
§6), paquete `led-rgb`. La Freenove tiene uno en la placa (GPIO48), pero queda
oculto bajo la bandeja: para verlo, cablee uno en el agujero del panel. En la
XIAO: GPIO44 (D7).

El agujero del panel mide 5,2 mm (`led_d`): está hecho para un LED
direccionable **pasante de 5 mm** (PL9823, APA106), metido desde abajo. Un
píxel WS2812B en su pequeña placa redonda (unos 10 mm), pegado bajo el
agujero, también vale. Una regleta de 8 LED (51 x 10 mm) es demasiado larga
para el panel por defecto: quedan 22 mm entre la pantalla y el tercer botón.

**Cableado**: 5 V, GND, y la entrada de datos (DIN) en el pin.

**Orden de colores**: `rgb_led_order: RGB` para un LED pasante de 5 mm; `GRB`,
por defecto, para un WS2812. Con el orden equivocado el rojo y el verde se
intercambian: un resultado `ok` se encendería en rojo.

**CAD**: `deck_leds` = 0, 1 o 3 agujeros.

### 3.8 Tarjeta de memoria

Con una tarjeta micro-SD (FAT32) el aparato guarda las fotos de cada
calibración y las últimas medidas de cada test (§6). En la Freenove va en la
ranura de la placa (paquete `sd-card-freenove`); en la XIAO, en la ranura de
la placa de ampliación Sense (paquete `sd-card-xiao`).

### 3.9 Pines, y lo que no va junto

Pines por defecto; cada uno se cambia con una sustitución (`light_pin`,
`button_a_pin`, `sled_pin`, `battery_pin`…), vea §4.

| Función | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Luz | GPIO14 | GPIO1 (D0) |
| Pantalla SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Botón A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Mando A / B (su pulsador es el botón A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Interruptor del cajón | GPIO42 (el pin del botón C) | GPIO4 (el pin del botón C) |
| Zumbador | GPIO3 | GPIO43 (D6) |
| LED RGB | GPIO48 (en la placa) | GPIO44 (D7) |
| Medida de la batería | GPIO2 | GPIO9 (D10) |
| Amplificador I2S LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Tarjeta de memoria | ranura de la placa: GPIO38 / 39 / 40 | placa de ampliación: GPIO7 / 8 / 9 / 21 |

Lo que no va junto:

- el interruptor del cajón y un tercer botón (mismo pin), salvo que el
  interruptor tenga otro pin;
- interruptor del cajón y mando: el contacto B del mando está en ese mismo
  pin. Dé otro al interruptor del cajón con `sled_pin`, por ejemplo el pin de
  la medida de la batería cuando no se mide el nivel (GPIO2 en la Freenove;
  GPIO9 en la XIAO, que también ocupa la tarjeta de memoria);
- zumbador y altavoz;
- en la Freenove, altavoz y tarjeta de memoria (mismos pines);
- en la XIAO la tarjeta de memoria ocupa D8 a D10: ni altavoz ni medida de la
  batería en esos pines.

ESPHome avisa de que GPIO3 (el zumbador de la Freenove) es un pin de
arranque (strapping): inofensivo para una salida que reposa en bajo.

### 3.10 Lista de piezas, con referencias

Para la placa principal (`deck_power` = 2), vea su propia lista: [**Lista de componentes**](parts.es.md).

Referencias tomadas en diciembre de 2026. Las piezas sin marca (pantallas,
módulos cargadores, tiras) cambian de un vendedor a otro: compruebe sus medidas
antes de imprimir. Ninguna se ha probado todavía con el aparato.

**Montaje mínimo**

| Pieza | Referencia | Cant. | Notas |
|---|---|---|---|
| Placa con cámara | Freenove ESP32-S3-WROOM CAM, ref. **FNK0085**; o Seeed Studio XIAO ESP32S3 Sense, ref. **113991115** | 1 | La variante de 16 MB de la Freenove (FNK0085B) también vale. La XIAO Sense viene con su cámara y su placa micro-SD; su sensor es un OV2640 o un OV3660 según el lote |
| Tira LED | tira COB («FCOB») blanca de **5 V**, 320 LED/m, CRI 90 o más, 4000 K, 8 mm de ancho; por ejemplo SuperLightingLED FSLDRCOB-5V | 20 cm | cuatro trozos de 5 cm |
| MOSFET | **IRLZ44N** (encapsulado TO-220); o un módulo listo para cablear «dual AOD4184» (34 x 17 mm), conmutado con 3,3 V | 1 | ningún módulo IRF520 |
| Resistencias | 220 Ω y 10 kΩ, 1/4 W | 1 + 1 | con el IRLZ44N |
| Testigos grises | cartulina gris neutra 18 % (carta gris de fotógrafo) | 2 cuadrados de 20 mm | |
| Filamento | negro mate para la campana, el cajón y el sombrero; blanco mate para las placas; natural o blanco para el difusor de 0,8 mm | | PLA o PETG |
| Alimentación | cargador USB de 5 V, 1 A o más, y su cable USB-C | 1 | |
| Soporte de placa | tornillos autorroscantes M3 x 8; filamento de 1,75 mm | 2 tornillos, 2 trozos de 6 mm | la brida de la placa Freenove; los pasadores del soporte |

**Opciones**

| Opción | Pieza | Referencia | Cant. |
|---|---|---|---|
| Interruptor del cajón | interruptor reed | **MKA-14103**, clase 10-15 AT; o Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | imán | neodimio N35, disco de 10 x 2 mm | 1 |
| Bandeja superior | tornillos del panel | M3 x 8 autorroscantes | 4 |
| Pantalla | módulo OLED I2C de 4 pines | 0,96" SSD1306 128x64; o 0,91" SSD1306 128x32; o 1,3" SH1106 128x64 | 1 |
| Botones | interruptores de teclado | Cherry MX o compatibles (Gateron, Kailh), montaje en placa, con sus teclas | 1 a 3 |
| | o pulsadores redondos | **PBS-33B** (agujero de 12 mm) | 1 a 3 |
| | o mando | codificador EC11, o módulo KY-040 (con su tuerca en el panel, `deck_button_type` = 3) | 1 |
| Batería | batería | LiPo **103450**, 3,7 V, 2000 mAh, con circuito de protección; por ejemplo Jauch LP103450JH+PCM+PTC | 1 |
| | cargador (Freenove) | **módulo TP4056 USB-C con protección** (chips TC4056A y DW01A), 28 x 17,5 mm: su toma es la del aparato | 1 |
| | elevador de 5 V | módulo **MT3608** con entrada USB-C, 30 x 17,5 mm (a ajustar), o elevador de 5 V fijo de 1 A o más | 1 |
| | toma de panel | **toma USB-C hembra a presión, 2 cables** (agujero de 13,5 x 5,45 mm, pletina de 17,7 x 9,4 mm) (solo con `usbc_panel` = 1) | 1 |
| | en lugar del MOSFET | **placa de relé de 5 V, 1 canal**, con un agujero en cada esquina (relé JQC3F-05VDC-C, pines S + -); o la estrecha con optoacoplador (SRD-05VDC-SL-C, 35,2 x 16,2 mm, pines V G T, `relay_holes` = 2) | 1 |
| | divisor | resistencias de 100 kΩ | 2 |
| Sonido | zumbador | TDK **PS1240P02BT**: piezo pasivo de 12,2 x 6,5 mm, cableado directamente al pin | 1 |
| | o zumbador «12085» | zumbador magnético pasivo de 12 x 8,5 mm, con transistor S8050 o 2N2222, 1 kΩ y diodo 1N4148 | 1 |
| | o amplificador y altavoz | amplificador I2S **MAX98357A** (Adafruit 3006) y altavoz de 28 mm, 8 Ω, 2 W | 1 + 1 |
| LED de estado | LED direccionable de 5 mm | **PL9823-F5** o **APA106-F5** (con `rgb_led_order: RGB`) | 1 |
| Tarjeta de memoria | micro-SD | 32 GB como máximo, formateada en FAT32 | 1 |

Dos trampas: los zumbadores electromagnéticos pasivos de 16 Ω (a menudo
marcados «12085») consumen demasiado para un pin, necesitan un transistor; y
no debe usarse una batería sin circuito de protección.

## 4. Instalar el firmware

**Imagen lista.** Las versiones llevan cuatro imágenes (`freenove-oled096`,
`freenove-oled091`, `xiao-oled096`, `xiao-oled091`), cada una con pantalla,
tres botones y zumbador (más el LED de estado y la tarjeta de memoria en la
Freenove). Lo que no esté cableado se ignora.

1. Conecte la placa por USB, abra <https://web.esphome.io> (Chrome o Edge),
   *Connect*, *Install*, elija `reef-colorimeter-<image>.factory.bin`.
2. Dele su Wi-Fi desde esa página, o sáltelo: el aparato abre entonces su
   punto de acceso `reef-colorimeter-xxxxxx` y su página está en
   <http://192.168.4.1>.
3. Home Assistant lo descubre; el panel de ESPHome propone *adoptarlo* y
   escribe el YAML de abajo.

**Su propio YAML.** Copie [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
y conserve las líneas de lo que haya cableado. Los paquetes de las opciones
están descritos en §3. Cada uno es un archivo corto y comentado de
`esphome/packages/`: abra uno para ver lo que hace la opción y para cambiarla
(melodías, duraciones de pulsación, colores del LED…).

## 5. Primera configuración

Abra la página del aparato: `http://<su dirección>/`.

**Puesto** (una vez). Ponga la placa blanca del vial en la cámara. Haga una
foto, y coloque encima el círculo del vial, la zona blanca y las pastillas de
referencia (los testigos grises). El botón de exposición busca el ajuste de la
cámara que pone la zona blanca al nivel correcto y lo bloquea para todas las
fotos siguientes. Guarde.
*Clear the exposure* la olvida, para volver a empezar.

**Calibración** (una vez por test; de nuevo más o menos una vez al año, o
cuando la luz haya cambiado). Elija el test, meta la placa de calibración con
la carta del kit y fotografíela; ajuste el marco sobre la carta (las muestras
se colocan según el catálogo, corrija si hace falta) y lea los colores; vuelva
a poner la placa del vial **vacía** y fotografíela. Opcional: viales de valor
conocido sustituyen a la carta impresa.

**Ajustes.** El acuario de reeftank, el envío automático, los tiempos de
reacción, los recordatorios, los sonidos. Los botones y la pequeña pantalla
están reproducidos ahí, para probarlos antes de cablear.

## 6. Uso diario

### Temporizadores de reacción

Cada test tiene su tiempo de espera entre el último reactivo y la lectura (del
catálogo; ponga el suyo en *Ajustes*). Lance el temporizador de un test cuando
añada su último reactivo. Varios corren a la vez:

> Preparo el yodo (20 min) y lanzo su temporizador. Un minuto después preparo
> el nitrato (9 min) y lanzo su temporizador. A los 10 min el aparato pita:
> **NO3 listo**. Va primero a la cámara. A los 20 min: **I listo**.

Cuando una reacción termina, el aparato pita, el LED late en amarillo, la
pantalla y la tarjeta muestran el test y lo seleccionan. Si se queda sin leer,
lo recuerda cada minuto (cinco veces por defecto).

![Temporizadores](../img/page-timers.png)

### Medida y reconocimiento del test

Elija el test, o deje **AUTO**: el vial se lee en cada escala calibrada y el
aparato se queda con los tests a los que corresponde su color.

- Un solo test posible (el naranja del yodo): ese.
- Varios tests del mismo tono (un morado claro es nitrito **o** nitrato): si
  solo el vial de uno de ellos esperaba su temporizador, es ese. Si no, el
  aparato **pregunta**: enumera los tests posibles con el valor que daría cada
  uno.
- Ninguna escala corresponde: la más cercana se indica como error y no se
  envía nada.

Cada resultado es `ok`, `warning` o `error`; por defecto solo se envía `ok`.

### Tres salvaguardas

- **Cámara vacía.** En cada calibración el aparato recuerda cómo se ve la
  placa sin vial. Una medida que encuentra lo mismo responde «sin vial» en
  lugar de un valor (ajuste *Cámara vacía*, 0 para desactivarlo).
- **¿Reacción terminada?** Con *Volver a leer tras* (30 s por ejemplo) el
  color se lee una segunda vez: el valor es la segunda lectura, y un color que
  se ha movido entre tanto convierte el resultado en `warning` («el color
  todavía cambia»), que no se envía. Desactivado por defecto: alarga la medida
  otro tanto.
- **Interruptor del cajón** (opción de §3.1). Ninguna medida con el cajón
  abierto. Cuando se cierra sobre un vial que esperaba su temporizador, la
  medida arranca sola (*Medir al cerrar el cajón*: nunca, cuando un vial está
  listo, siempre).

### Tarjeta de memoria

Con una tarjeta micro-SD (opción de §3.8) el aparato guarda en ella las fotos
de **cada calibración** (la carta del kit, la placa vacía) con su archivo, y
las **últimas medidas de cada test** (20 por defecto) con su foto y todo el
detalle de la lectura. Véalas en la pestaña *Debug* de la página, o lea la
tarjeta en un ordenador (`reef-colorimeter/measurements/<test>/`,
`.../calibrations/<test>/`). Sin tarjeta nada cambia: la memoria flash guarda
lo que el aparato necesita, y las 10 últimas medidas de todos los tests.

### Pantalla y botones

| | 1 botón | 2 botones | 3 botones | mando |
|---|---|---|---|---|
| Test siguiente | pulsación corta | A corta | A corta | girar |
| Test anterior | | | A larga | girar |
| Medir / confirmar | pulsación larga (0,7 s) | B corta | B corta | pulsar |
| Lanzar / parar el temporizador del test mostrado | doble pulsación | B larga | C | pulsación larga |
| Volver (abandonar una pregunta, descartar un vial listo, volver a AUTO) | 3 s | A larga | B larga | 3 s |

**Tras un resultado**, una vez que Home Assistant ha respondido (uno o dos
segundos, vea
[Registro de los valores, dosificación asistida](#registro-de-los-valores-dosificación-asistida)),
la pantalla añade la tendencia respecto al valor anterior: `ppb -10 (60)` se
lee «10 menos que los 60 de la última vez». Cuando una bomba dosificadora
propone otra dosis, la línea de abajo dice `OK: dose 2.1>2.5`. **OK** abre
entonces la pregunta (la bomba, la dosis que tomaría); **OK otra vez la
aplica**. Cualquier otro botón, o dos minutos sin respuesta, deja la bomba
como está: la propuesta queda pendiente en Home Assistant. Si no hay nada que
responder (`dose 2.1 confirmed`, `suspect: test again`, o ninguna bomba para
ese parámetro), cualquier botón acusa recibo del resultado como antes.

LED de estado: apagado, nada que hacer; azul, midiendo; amarillo latiendo, un
vial está listo; morado latiendo, una pregunta: ¿qué test? o ¿aplicar esta
dosis?; verde, naranja, rojo: resultado `ok`, `warning`, `error`.

![Sucesión de las pantallas](../img/screen-flow.svg)

*Sucesión de las pantallas (con el mando; para los botones, vea la tabla anterior).*

### El menú

La lista de tests termina con **MENU**; **OK** lo abre. En el menú:

| | 1 botón | 2 botones | 3 botones | mando |
|---|---|---|---|---|
| Línea siguiente / anterior | pulsación corta | A corto | A corto / A largo | girar |
| Abrir, hacer | pulsación larga (0,7 s) | B corto | B corto | pulsar |
| Subir un nivel | doble pulsación | B largo | C | pulsación larga |
| Salir del menú | 3 s | A largo | B largo | 3 s |

Se cierra solo tras un minuto sin pulsar.

Con el mando, las listas se detienen en la primera y la última línea; con
botones vuelven a empezar.

![Mapa del menú](../img/menu-map.svg)

*Las páginas del menú. En verde: actúa y sale del menú. En naranja: actúa y se queda. En gris: solo informa. `*`: con el paquete `sleep` o `battery`. `< Back` sube un nivel.*

![Páginas del menú](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, luego los tests (agrupados por marca a partir de 6)
├─ Timers         en curso (OK = cancelar), Start... para lanzar uno
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  antigüedad de la calibración, ! pasado un año
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       versión, Restart
└─ Power off      sueño profundo, tras confirmar (sleep / battery)
```

*My tests* quita un test de los botones y del menú sin tocar su calibración;
la página también lo ajusta (*Settings*, columna *On the device*).
*Results > Send waiting* envía en el acto los valores que esperan a Home
Assistant, *Dose to confirm* vuelve a abrir la pregunta de la bomba. Una
calibración coloca las muestras sobre una foto: el menú solo indica la
dirección de la página. *Sleep after* y *Power off* solo aparecen con el
paquete `sleep` o `battery`. Los textos de la pantalla están en inglés.

## 7. Home Assistant

**Entidades**: último valor, último resultado, estado, temporizadores de
reacción, valores en espera, botón *Medir*, cámara de la cámara de medida, luz
de la cámara de medida (más LED, batería, voz, actualización del firmware con
sus opciones).

Con el paquete `sleep` o `battery`, el botón *Power off* pone el aparato en
reposo al instante, sin confirmación: los temporizadores en curso se pierden.
No hace nada durante una medida. En reposo, el aparato no está en la red: solo
el botón A (el pulsador del mando) lo despierta, no Home Assistant.

También están dos ajustes del paquete `sleep`: *Automatic sleep* (apagado: el
aparato solo entra en reposo si se le pide) y *Sleep after*, de 1 a 120 minutos
sin actividad. Siguen al menú y a la página.

El sensor *Status* pasa a `sleeping` justo antes del reposo y conserva ese valor
hasta que el aparato despierta; si desaparece sin dormirse (sin corriente), queda *no disponible*.

**Acciones** (`esphome.<nombre>_...`): `measure` (test: un id, `auto`, o vacío
para el test seleccionado), `timer_start` (test, seconds: 0 = el tiempo del
test), `timer_cancel`, `choose`, `discard`, `send_waiting`, `power_off`, `dose_answer`
(advice: el id de una dosis propuesta tal como la da `get_state`; apply: true
para ajustarla en la bomba, false para dejarla pendiente), `get_state`.

**Eventos**: `esphome.reef_colorimeter_measurement` (test, parameter, value,
unit, status, time) y `esphome.reef_colorimeter_timer` (event: started /
finished / reminder, test, label, name).

### Tarjeta Lovelace

![Tarjeta](../img/card-timers.png)

Este botón abre la tarjeta en el **Marketplace** de su Home Assistant; después,
*Instalar* y recargue la página:

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Antes de Home Assistant 2026.11, el mismo botón abre HACS. La tarjeta es un
repositorio personalizado: hace falta una cuenta de GitHub vinculada al
Marketplace.

A mano: copie `dist/reef-colorimeter-card.js` en `config/www/`, añada
`/local/reef-colorimeter-card.js` como recurso del panel (módulo JavaScript).

La tarjeta encuentra sola los colorímetros de Home Assistant: su nombre, su
página y su sensor de estado. Si hay varios, muestra una lista; para fijarla en
uno de ellos, elíjalo en el editor de la tarjeta, o en YAML:

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # opcional
```

Muestra los temporizadores, lanza la medida, pregunta cuando dos tests tienen
el mismo color, y muestra el último resultado con su tendencia y la dosis que
una bomba propone a partir de él (*Aplicar* / *Ahora no*, vea abajo).

El botón ⏻, arriba, pone el aparato en reposo tras confirmación (paquete
`sleep` o `battery`).

**Puesto y calibración desde la tarjeta.** El botón ◎ abre estas dos pantallas
de la página en una ventana. Pasan por Home Assistant: funciona con HTTPS y
fuera de casa, sin pedir la contraseña de la página.

![La dosis propuesta, en la tarjeta](../img/card-dose.png)

### Registro de los valores, dosificación asistida

Cada valor se registra con `reeftank.water_test` (acuario, parámetro, valor,
fecha de la medida): indique el acuario en el YAML (`aquarium:`) o en
*Ajustes*. El sensor de química de reeftank es donde las demás integraciones
leen el último test.

**La respuesta vuelve al aparato.** En la misma llamada, reeftank dice cómo se
compara el valor con el anterior, y pregunta a las bombas dosificadoras de ese
acuario qué deducen de él: un cabezal ReefDose (integración redsea) o un canal
Reefdoser EVO (integración aquamedic), o un cabezal Chihiros (integración reeftank), en **dosificación asistida** sobre ese
parámetro recalcula su dosis con el nuevo valor. La pantalla, la página y la
tarjeta Lovelace muestran entonces:

- la **tendencia**: cuánto se ha movido el valor, hacia arriba o hacia abajo,
  y desde qué valor (con su fecha en la página);
- para cada bomba, su **dosis actual y la que propone** (por ejemplo
  2,1 → 2,5 mL al día), con una nota cuando el cambio ha quedado limitado por
  el propio límite de la bomba (20 % por defecto);
- o **dosis confirmada** cuando la dosis actual es la correcta, o **repetir el
  test** cuando el valor no cuadra con lo que predice el historial de la
  bomba: no se propone ninguna dosis sobre un valor dudoso.

![La dosis propuesta, en la página](../img/page-dose.png)

**Sí o no.** No se cambia nada en una bomba sin su respuesta:

- **sí** (*Aplicar* en la página o en la tarjeta, OK dos veces en el aparato):
  la dosis se ajusta en la bomba mediante `reeftank.dose_apply`, y el aparato
  dice si la bomba la ha aceptado;
- **no** (*Ahora no*, cualquier otro botón, o sin respuesta): no se envía
  nada. La propuesta queda pendiente en Home Assistant, donde el propio botón
  de la bomba *Aplicar la dosis propuesta* sigue funcionando, y *Aplicar
  igualmente* se queda en la página y la tarjeta hasta la siguiente medida de
  ese parámetro.

Una propuesta que ya no es la actual (un test más reciente registrado entre
tanto, otra dosis ajustada en la bomba) se rechaza al aceptarla: no se aplica
nada y el aparato lo dice. Vuelva a medir, o mire la bomba en Home Assistant.

Lo que hace falta: las integraciones reeftank, redsea y aquamedic en una
versión que tenga el consejo de dosis (`reeftank.dose_advice` en
*Herramientas para desarrolladores > Acciones*); la bomba colocada en el
acuario de reeftank, en *dosificación asistida* sobre el parámetro, con su
concentración y el volumen de agua conocidos; y, como para registrar los
valores, el aparato autorizado a realizar acciones de Home Assistant (una
opción del aparato en la integración ESPHome). Con un reeftank más antiguo el
valor se sigue registrando, sin tendencia de Home Assistant ni dosis.

Sin Home Assistant, el aparato compara con el último valor que guardó él
mismo para ese parámetro (la página lo indica); los valores esperan y se
envían al reconectar, y la dosis se pide entonces para el último.

Para cualquier otro destino, una automatización sobre el evento
`esphome.reef_colorimeter_measurement` llama a la acción que quiera (por
ejemplo `redsea.record_measurement`). En el YAML, el disparador `on_dose` del
componente indica lo que ha respondido una bomba y qué ha sido de una
propuesta (un pitido, una frase hablada: vea `esphome/README.md`).

### Voz

Con el paquete `speaker` el aparato es un reproductor multimedia de Home
Assistant. El blueprint `homeassistant/reef_colorimeter_voice.yaml` dice la
frase que elija («El yodo está listo para la medida») al final de cada
temporizador, con cualquier síntesis de voz, en cualquier altavoz: el del
aparato, o un altavoz inteligente de la habitación si el aparato solo tiene
zumbador.

Sin Home Assistant, los paquetes `voice-fr` y `voice-en` hacen lo mismo con
frases guardadas en el firmware («Nitrate is ready for the measurement»), una
por parámetro habitual. La voz es un sintetizador libre, bastante mecánico:
`tools/make_voice.py` las vuelve a generar, y los archivos de `esphome/voice/`
pueden sustituirse por los suyos.

### MQTT

El paquete `mqtt` publica además los resultados (`<nombre>/measurement`) y los
temporizadores (`<nombre>/timer`).

## 8. Límites conocidos

- Nunca probado en hardware: el orden de colores del decodificador JPEG
  (*Intercambiar rojo y azul* en Ajustes si los colores leídos son
  incorrectos), la exposición bloqueada, los tiempos de los botones, el sonido
  y el amplificador I2S están por validar. El paquete `speaker` y las demás
  opciones de `test-all-options` las ha validado ESPHome, sin compilar.
- Las zonas de las escalas y los tiempos de reacción del catálogo (yodo
  20 min, nitrato 9 min) están marcados como «no verificados»; el nitrito no
  tiene tiempo en el catálogo: ponga el suyo.
- El umbral de cámara vacía, la tarjeta de memoria, el interruptor del cajón y
  la voz grabada tampoco han visto hardware.
- Los alojamientos del interruptor reed, del imán y de la placa del cargador
  están dibujados según las medidas habituales de esas piezas, sin tenerlas en
  la mano: mida las suyas antes de imprimir.
- El soporte de placa sigue las medidas tomadas en una placa Freenove; las de
  la cámara (altura de su base cuadrada, diámetro de su parte redonda) se han
  leído en fotos. Todavía no se ha impreso: cuente con ajustarlo tras una
  primera prueba.
- Tendencia y dosis propuesta: comprobadas con el código real de las tres
  integraciones en un Home Assistant de prueba (un valor registrado, el
  cabezal ReefDose y el canal Reefdoser respondiendo, la dosis ajustada en una
  bomba simulada) y con el aparato simulado para la página y la tarjeta; el
  lado del firmware compila pero nunca ha hablado con un Home Assistant real,
  y nunca se ha ajustado así una dosis en una bomba real. Compruebe las
  primeras en la bomba.
- La página no tiene contraseña por defecto (`username` / `password` bajo
  `reef_colorimeter:`). Cualquiera que pueda abrirla puede aceptar una dosis
  propuesta.

## 9. Desarrollo

```
make -C test/host                    # colour reading, timers, buttons, simulated chamber
python3 tools/mock_device.py         # pretend device: the page on http://127.0.0.1:8765
python3 test/page/test_page.py       # the page in a browser (Playwright)
python3 test/page/test_card.py       # the Lovelace card, same
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # the assembly and use video (with Home Assistant and assisted dosing), one file per language (after freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
