# Colorímetro de arrecife 🧪
> Parte del [**ecosistema ReefTech**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/es/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> ReefTech es la parte de acuario de [**ElwinTech**](https://elwinmage.github.io/elwintech/es/) — toda la casa en Home Assistant, con su vista 3D animada.
<p align="center">
  <img src="../../icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Idiomas disponibles: [<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/README.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/fr/README.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/de/README.de.md) <img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/it/README.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/nl/README.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pl/README.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pt/README.pt.md)

Lee en lugar del ojo los tests colorimétricos del agua de un acuario de
arrecife (nitrato, nitrito, yodo…): una cámara impresa en 3D, una placa
ESP32-S3 con cámara, un firmware ESPHome y una tarjeta de Home Assistant.

## 🎬 Vídeo

![Montaje y uso del colorímetro, 2 minutos](../img/video-en.webp)

Dos minutos: la cámara montada pieza a pieza, las placas de calibración, tres
viales leídos uno tras otro, y luego los resultados que van por Wi-Fi a Home
Assistant y dos bombas dosificadoras que aplican la dosis que proponen.
Subtítulos en inglés, también [en francés](../img/video-fr.webp).

## Funciones

![La cámara en corte](../img/sections_default.png)

- El vial está en una cámara cerrada, siempre bajo la misma luz. La escala de
  colores de cada kit se fotografía una sola vez; unas pastillas grises
  visibles en cada foto corrigen la deriva de la luz.
- **Temporizadores de reacción**, varios a la vez: el primer vial listo es el
  primero en leerse, el aparato pita (o habla) y lo selecciona.
- **Reconoce el test** por el color del vial; cuando dos tests tienen el mismo
  tono (nitrito y nitrato), los temporizadores los distinguen, o el aparato
  pregunta.
- Tres salvaguardas: una cámara vacía da «sin vial» en lugar de un valor, una
  segunda lectura opcional detecta una reacción no terminada, y un interruptor
  en el cajón rechaza una medida con el cajón abierto (y la lanza cuando el
  cajón se cierra sobre un vial listo).
- Con una **tarjeta de memoria**, se guardan las fotos de cada calibración y
  las últimas medidas de cada test, con su foto.
- Funciona **solo** (pantalla y botones), **portátil** (su propio Wi-Fi y su
  página, sin Home Assistant) y con **Home Assistant** (entidades, acciones,
  tarjeta): el mismo firmware, todo a la vez. Los valores se registran en la
  integración [reeftank](https://github.com/Elwinmage/ha-reeftank-component);
  esperan en el aparato mientras Home Assistant no está.
- **Tendencia y dosis.** Un valor registrado vuelve con su evolución desde el
  anterior y con la dosis que cada bomba dosificadora en dosificación asistida
  propone a partir de él
  ([redsea](https://github.com/Elwinmage/ha-reefbeat-component) ReefDose,
  [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component) Reefdoser
  EVO, reeftank Chihiros): «yodo 50 ppb, 10 menos; dosis 2,1 → 2,5 mL al día». Sí la ajusta en la
  bomba, no la deja pendiente: en la pantalla, la página y la tarjeta.

> **Estado: 0.4.0, aún no probado en hardware real.** El firmware compila para
> las dos placas y su lógica se prueba en un ordenador con una cámara simulada;
> todavía no se ha impreso ninguna pieza. Vea los límites en la guía.

## La placa principal

![La placa principal](../img/main-board-3d.webp)

[**Lista de componentes**](parts.es.md): todo lo que hay que comprar para esta placa, por familias, con las marcas impresas en ella.

[**Vista 3D para girar**](../3d/main-board.html): descargar esta página y abrirla en un navegador; funciona sin red (vistas desde arriba y desde abajo, despiece, en la caja).

Todo en una sola placa: la placa de la cámara se enchufa por debajo; la pantalla, el mando, el cargador y el elevador van encima. Los archivos Gerber, la lista de componentes y las piezas impresas están en [`pcb/`](../../pcb/README.md) y `cad/exports/power-board/`. Todavía no se ha fabricado ninguna placa.

| | |
|---|---|
| ![case](../img/power-board-case.png) | ![below](../img/power-board-3d-below.png) |

## Guía

**[La guía](guide.es.md)**: el montaje mínimo (la cámara, una placa con cámara
y una iluminación), luego cada opción por separado: interruptor del cajón,
pantalla, botones, batería, sonido, LED de estado, tarjeta de memoria; el
firmware, la primera configuración, el uso diario y Home Assistant.

| | |
|---|---|
| ![Página del aparato](../img/page-choose.png) | ![Pantalla pequeña](../img/screen-096.png) ![Tarjeta Lovelace](../img/card-timers.png) ![Bandeja superior](../img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Proyectos relacionados

Los proyectos ReefTech encajan entre sí: las integraciones traen tu equipo a Home Assistant, la tarjeta lo muestra y lo controla, y el respaldo lo mantiene en marcha durante un corte. Cada uno funciona también por su cuenta.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Proyecto</th>
    <th>Función</th>
    <th>Funciona con</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Dispositivos Red Sea ReefBeat, controlados localmente sin cloud: ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun y ReefWave.<br />blueprint de alertas para modos anómalos, calibraciones y batería baja. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Bombas Aqua Medic a través de la API cloud Gizwits: bombas de movimiento EcoDrift y SmartDrift, bombas DC Runner de retorno y de skimmer, bombas dosificadoras Reefdoser EVO 1, EVO 3 y EVO 5.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>Comederos automáticos VSON a través de la API cloud VSON: el comedero WP8621 (alimentar, batería, aviso de poca comida) y detección genérica de cualquier otro dispositivo VSON. El WP8621 también puede funcionar totalmente local con ESPHome.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Seguimiento de limpieza y desgaste del equipo que Home Assistant no puede consultar: bombas de movimiento, bombas de retorno, skimmers, reactores, todo lo que mantienes a mano.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Vista gráfica interactiva de cada dispositivo en tu panel, y la única forma de editar programaciones avanzadas. Lee las tres integraciones mediante el contrato <code>reef_role</code> común, sin configuración del lado de la tarjeta. También dibuja los flujos de energía de reefbeatEnergyBackup. Su tarjeta de acuario da vida a su acuario con ha-reeftank-component.</td>
    <td>las cuatro integraciones, y ha-reeftank-component para el acuario</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>Una imagen viva de su acuario en el panel: su foto, iluminada por sus lámparas reales, con peces y corales animados, y sus dispositivos y entidades encima. Guarda los acuarios y su fauna, registra las alimentaciones.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Peces, corales y texturas de la tarjeta de acuario, descargados y mantenidos al día por ha-reeftank-component.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(este repositorio)</i></td>
    <td>🚧 <b>En desarrollo.</b> Una cámara impresa en 3D y una cámara ESP32-S3 que leen en lugar del ojo los tests colorimétricos del agua (nitrato, nitrito, yodo…), solas o desde Home Assistant. Valores registrados en ha-reeftank-component, con su tendencia y la dosis que una ReefDose, una Reefdoser EVO o una bomba Chihiros en dosificación asistida propone a partir de ellos, aplicada tras su sí.</td>
    <td>ha-reeftank-component, y ha-reefbeat-component o ha-aquamedic-component para la dosificación asistida (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>En desarrollo.</b> Un depurador de CO₂ con recirculación (cal sodada) impreso en 3D: el aire del vaso del skimmer vuelve a pasar por la cal sodada en lugar de salir a la habitación. Con su trampa de agua y su seguimiento en Home Assistant: desgaste de la cal sodada visto por una cámara, caudal de aire y nivel de la trampa, su propia tarjeta Lovelace y un blueprint para las tres alertas.</td>
    <td>por su cuenta: incluye su tarjeta Lovelace y su blueprint</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Blueprints de automatización comunes a todo el ecosistema: mantenimientos vencidos encontrados por el contrato <code>reef_role</code>, dispositivos que dejaron de responder, una prueba periódica de calentadores y una vigilancia de relés. Ocho idiomas.</td>
    <td>las cuatro integraciones</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Respaldo por batería ante cortes de luz. Un pack 24V LiFePO₄ gobernado por una Raspberry Pi, con degradación progresiva de la velocidad de las bombas según el estado de carga.</td>
    <td>por su cuenta, o junto a ha-reefbeat-component y ha-reef-card</td>
  </tr>
</table>

Todos están documentados juntos en la [página del proyecto ReefTech](https://elwinmage.github.io/reeftank/).

<!-- ecosystem:end -->

## Contenido del repositorio

```
cad/           las piezas impresas: modelo FreeCAD, generador, validación, STL/STEP   (cad/README.md)
esphome/       el firmware
  components/reef_colorimeter/   el componente ESPHome (C++), su página (index.html)
  packages/    un YAML por placa y por opción: pantalla, botones, zumbador, altavoz, voz, LED,
               batería, tarjeta de memoria, interruptor del cajón, MQTT, luz por MOSFET o por relé
  voice/       las frases habladas de los paquetes de voz
  builds/      las imágenes listas de las versiones
  reef-colorimeter.yaml          configuración para copiar y adaptar
dist/          la tarjeta de Home Assistant
pcb/           placa principal (placa de la cámara, pantalla, mando, cargador, 5 V, corte, luz, zumbador): proyecto KiCad, archivos Gerber, lista de componentes (pcb/README.md)
homeassistant/ blueprint: anunciar qué vial está listo
doc/           la guía en ocho idiomas (doc/<idioma>/), sus imágenes y el vídeo (doc/img)
test/          pruebas en ordenador (cámara simulada) y pruebas en navegador de la página y de la tarjeta
tools/         aparato simulado para el desarrollo, copia del catálogo, imágenes de la documentación,
               frases habladas (make_voice.py), el vídeo (video/)
```

Los tests que puede leer vienen de
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (tests de
agua con escala de colores); hay una copia integrada, y el aparato la
actualiza una vez al día cuando tiene red.

## Licencia

MIT, vea [LICENSE](../../LICENSE). Las fuentes DejaVu de `cad/fonts` y
`esphome/fonts` tienen su propia licencia (`DejaVu-LICENSE.txt`).
