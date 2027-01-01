# Colorímetro de recife 🧪
> Parte do [**ecossistema ReefTech**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/pt/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> O ReefTech é o polo de aquário do [**ElwinTech**](https://elwinmage.github.io/elwintech/pt/) — toda a casa no Home Assistant, com a sua vista 3D animada.
<p align="center">
  <img src="../../icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Idiomas disponíveis: [<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/README.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/fr/README.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/de/README.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/es/README.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/it/README.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/nl/README.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pl/README.pl.md) <img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>

Lê no lugar do olho os testes colorimétricos da água de um aquário de recife
(nitrato, nitrito, iodo…): uma câmara impressa em 3D, uma placa ESP32-S3 com
câmara, um firmware ESPHome e um cartão do Home Assistant.

## 🎬 Vídeo

![Montagem e utilização do colorímetro, 2 minutos](../img/video-en.webp)

Dois minutos: a câmara montada peça a peça, as placas de calibração, três
frascos lidos um após o outro, e depois os resultados a seguirem por Wi-Fi para
o Home Assistant e duas bombas doseadoras a aplicarem a dose que propõem.
Legendas em inglês, também [em francês](../img/video-fr.webp).

## Funcionalidades

![A câmara em corte](../img/sections_default.png)

- O frasco fica numa câmara fechada, sempre sob a mesma luz. A escala de cores
  de cada kit é fotografada uma única vez; pastilhas cinzentas visíveis em cada
  foto corrigem a deriva da luz.
- **Temporizadores de reação**, vários ao mesmo tempo: o primeiro frasco pronto
  é o primeiro a ser lido, o aparelho apita (ou fala) e seleciona-o.
- **Reconhece o teste** pela cor do frasco; quando dois testes têm a mesma
  tonalidade (nitrito e nitrato), os temporizadores distinguem-nos, ou o
  aparelho pergunta.
- Três salvaguardas: uma câmara vazia dá «sem frasco» em vez de um valor, uma
  segunda leitura opcional deteta uma reação não terminada, e um interruptor na
  gaveta recusa uma medição com a gaveta aberta (e inicia-a quando a gaveta se
  fecha sobre um frasco pronto).
- Com um **cartão de memória**, guardam-se as fotos de cada calibração e as
  últimas medições de cada teste, com a respetiva foto.
- Funciona **sozinho** (ecrã e botões), **portátil** (o seu próprio Wi-Fi e a
  sua página, sem Home Assistant) e com o **Home Assistant** (entidades, ações,
  cartão): o mesmo firmware, tudo ao mesmo tempo. Os valores são registados na
  integração [reeftank](https://github.com/Elwinmage/ha-reeftank-component);
  esperam no aparelho enquanto o Home Assistant não estiver disponível.
- **Tendência e dose.** Um valor registado volta com a sua evolução desde o
  anterior e com a dose que cada bomba doseadora em doseamento assistido
  propõe a partir dele
  ([redsea](https://github.com/Elwinmage/ha-reefbeat-component) ReefDose,
  [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component) Reefdoser
  EVO, reeftank Chihiros): «iodo 50 ppb, menos 10; dose 2,1 → 2,5 mL por dia». Sim aplica-a na
  bomba, não deixa-a pendente: no ecrã, na página e no cartão.

> **Estado: 0.4.0, ainda não experimentado em hardware real.** O firmware
> compila para as duas placas e a sua lógica é testada num computador com uma
> câmara simulada; ainda nenhuma peça foi impressa. Veja os limites no guia.

## A placa principal

![A placa principal](../img/main-board-3d.webp)

[**Lista de componentes**](parts.pt.md): tudo o que é preciso comprar para esta placa, por famílias, com as marcas impressas nela.

[**Vista 3D para rodar**](../3d/main-board.html): descarregar esta página e abri-la num navegador; funciona sem rede (vistas de cima e de baixo, explodida, na caixa).

Tudo numa só placa: a placa da câmara encaixa por baixo; o ecrã, o botão rotativo, o carregador e o elevador ficam por cima. Os ficheiros Gerber, a lista de componentes e as peças a imprimir estão em [`pcb/`](../../pcb/README.md) e `cad/exports/power-board/`. Ainda não foi fabricada nenhuma placa.

| | |
|---|---|
| ![case](../img/power-board-case.png) | ![below](../img/power-board-3d-below.png) |

## Guia

**[O guia](guide.pt.md)**: a montagem mínima (a câmara, uma placa com câmara
e uma iluminação), depois cada opção à parte: interruptor da gaveta, ecrã,
botões, bateria, som, LED de estado, cartão de memória; o firmware, a primeira
configuração, a utilização diária e o Home Assistant.

| | |
|---|---|
| ![Página do aparelho](../img/page-choose.png) | ![Ecrã pequeno](../img/screen-096.png) ![Cartão Lovelace](../img/card-timers.png) ![Plataforma superior](../img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Projetos relacionados

Os projetos ReefTech encaixam-se entre si: as integrações trazem o seu equipamento para o Home Assistant, o cartão mostra-o e comanda-o, e o backup mantém-no a funcionar durante um corte. Cada um funciona também sozinho.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Projeto</th>
    <th>Função</th>
    <th>Funciona com</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Aparelhos Red Sea ReefBeat, comandados localmente sem cloud: ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun e ReefWave.<br />blueprint de alertas para modos anómalos, calibrações e bateria fraca. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Bombas Aqua Medic através da API cloud Gizwits: bombas de circulação EcoDrift e SmartDrift, bombas DC Runner de retorno e do escumador, bombas doseadoras Reefdoser EVO 1, EVO 3 e EVO 5.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>Alimentadores automáticos VSON através da API cloud VSON: o alimentador WP8621 (alimentar, bateria, aviso de pouca comida) e deteção genérica de qualquer outro dispositivo VSON. O WP8621 também pode funcionar totalmente local com ESPHome.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Acompanhamento da limpeza e do desgaste do equipamento que o Home Assistant não consegue interrogar: bombas de circulação, bombas de retorno, escumadores, reatores, tudo o que trata à mão.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Vista gráfica interativa de cada aparelho no seu painel, e a única forma de editar os programas avançados. Lê as três integrações através do contrato <code>reef_role</code> comum, sem configuração do lado do cartão. Desenha também os fluxos de energia do reefbeatEnergyBackup. O seu cartão de aquário dá vida ao seu aquário com o ha-reeftank-component.</td>
    <td>as quatro integrações, e o ha-reeftank-component para o aquário</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>Uma imagem viva do seu aquário no painel: a sua foto, iluminada pelas suas lâmpadas reais, com peixes e corais animados, e os seus dispositivos e entidades. Guarda os aquários e a sua fauna, regista as alimentações.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Peixes, corais e texturas do cartão de aquário, transferidos e mantidos atualizados pelo ha-reeftank-component.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(este repositório)</i></td>
    <td>🚧 <b>Em desenvolvimento.</b> Uma câmara impressa em 3D e uma câmara ESP32-S3 que leem no lugar do olho os testes colorimétricos da água (nitrato, nitrito, iodo…), sozinhas ou a partir do Home Assistant. Valores registados no ha-reeftank-component, com a sua tendência e a dose que uma ReefDose, um Reefdoser EVO ou uma bomba Chihiros em doseamento assistido propõe a partir deles, aplicada depois do seu sim.</td>
    <td>ha-reeftank-component, e ha-reefbeat-component ou ha-aquamedic-component para o doseamento assistido (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>Em desenvolvimento.</b> Um depurador de CO₂ com recirculação (cal sodada) impresso em 3D: o ar do copo do escumador volta a passar pela cal sodada em vez de sair para a divisão. Com o seu coletor de água e o seu acompanhamento no Home Assistant: consumo da cal sodada visto por uma câmara, fluxo de ar e nível do coletor, o seu próprio cartão Lovelace e um blueprint para os três alertas.</td>
    <td>sozinho: o cartão Lovelace e o blueprint vêm incluídos</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Blueprints de automação comuns a todo o ecossistema: manutenções em atraso encontradas pelo contrato <code>reef_role</code>, aparelhos que ficaram inacessíveis, um teste periódico dos aquecedores e uma vigilância dos relés. Oito idiomas.</td>
    <td>as quatro integrações</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Backup por bateria em caso de corte. Um pack 24V LiFePO₄ comandado por um Raspberry Pi, com degradação progressiva da velocidade das bombas conforme o estado de carga.</td>
    <td>sozinho, ou a par do ha-reefbeat-component e do ha-reef-card</td>
  </tr>
</table>

Estão todos documentados em conjunto na [página do projeto ReefTech](https://elwinmage.github.io/reeftank/).

<!-- ecosystem:end -->

## Conteúdo do repositório

```
cad/           as peças impressas: modelo FreeCAD, gerador, validação, STL/STEP   (cad/README.md)
esphome/       o firmware
  components/reef_colorimeter/   o componente ESPHome (C++), a sua página (index.html)
  packages/    um YAML por placa e por opção: ecrã, botões, besouro, altifalante, voz, LED,
               bateria, cartão de memória, interruptor da gaveta, MQTT, luz por MOSFET ou por relé
  voice/       as frases faladas dos pacotes de voz
  builds/      as imagens prontas das versões
  reef-colorimeter.yaml          configuração para copiar e adaptar
dist/          o cartão do Home Assistant
pcb/           placa principal (placa da câmara, ecrã, botão rotativo, carregador, 5 V, corte, luz, besouro): projeto KiCad, ficheiros Gerber, lista de componentes (pcb/README.md)
homeassistant/ blueprint: anunciar que frasco está pronto
doc/           o guia em oito idiomas (doc/<idioma>/), as suas imagens e o vídeo (doc/img)
test/          testes no computador (câmara simulada) e testes no navegador da página e do cartão
tools/         aparelho simulado para o desenvolvimento, cópia do catálogo, imagens da documentação,
               frases faladas (make_voice.py), o vídeo (video/)
```

Os testes que consegue ler vêm do
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (testes de
água com escala de cores); há uma cópia integrada, e o aparelho atualiza-a uma
vez por dia quando tem rede.

## Licença

MIT, veja [LICENSE](../../LICENSE). As fontes DejaVu de `cad/fonts` e
`esphome/fonts` têm a sua própria licença (`DejaVu-LICENSE.txt`).
