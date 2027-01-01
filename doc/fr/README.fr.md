# Colorimètre récifal 🧪
> Fait partie de l'[**écosystème ReefTech**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> ReefTech est le pôle aquarium d'[**ElwinTech**](https://elwinmage.github.io/elwintech/) — toute la maison dans Home Assistant, avec sa vue 3D animée.
<p align="center">
  <img src="../../icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Langues disponibles: [<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/README.md) <img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/de/README.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/es/README.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/it/README.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/nl/README.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pl/README.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pt/README.pt.md)

Lit à la place de l'œil les tests colorimétriques de l'eau d'un aquarium récifal
(nitrate, nitrite, iode…) : une chambre imprimée en 3D, une carte ESP32-S3 avec
caméra, un firmware ESPHome et une carte Home Assistant.

## 🎬 Vidéo

![Montage et utilisation du colorimètre, 2 minutes](../img/video-fr.webp)

Deux minutes : la chambre montée pièce par pièce, les plaques d'étalonnage,
trois fioles lues l'une après l'autre, puis les résultats qui partent en Wi-Fi
vers Home Assistant et deux pompes doseuses qui prennent la dose qu'elles
proposent. Existe aussi [sous-titrée en anglais](../img/video-en.webp).

## Fonctionnalités

![La chambre en coupe](../img/sections_default.png)

- La fiole est posée dans une chambre fermée, toujours sous la même lumière.
  L'échelle de couleurs de chaque kit est photographiée une fois ; des pastilles
  grises visibles sur chaque photo corrigent la dérive de la lumière.
- **Minuteries de réaction**, plusieurs à la fois : la première fiole prête est
  la première lue, l'appareil bipe (ou parle) et la sélectionne.
- **Reconnaît le test** à la couleur de la fiole ; quand deux tests ont la même
  teinte (nitrite et nitrate), les minuteries les départagent, ou l'appareil
  pose la question.
- Trois garde-fous : une chambre vide donne « pas de fiole » au lieu d'une
  valeur, une seconde lecture facultative repère une réaction pas terminée, et
  un contact sur le tiroir refuse une mesure tiroir ouvert (et la lance quand le
  tiroir se ferme sur une fiole prête).
- Avec une **carte mémoire**, les photos de chaque étalonnage et les dernières
  mesures de chaque test sont gardées, avec leur photo.
- Fonctionne **seul** (écran et boutons), **en portable** (son propre Wi-Fi et sa
  page, sans Home Assistant) et avec **Home Assistant** (entités, actions,
  carte) : le même firmware, en même temps. Les valeurs sont enregistrées dans
  l'intégration [reeftank](https://github.com/Elwinmage/ha-reeftank-component) ;
  elles attendent dans l'appareil quand Home Assistant est absent.
- **Tendance et dose.** Une valeur enregistrée revient avec son évolution depuis
  la précédente et avec la dose que chaque pompe doseuse en dosage assisté en
  déduit ([redsea](https://github.com/Elwinmage/ha-reefbeat-component) ReefDose,
  [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component) Reefdoser
  EVO, reeftank Chihiros) : « iode 50 ppb, 10 de moins ; dose 2,1 → 2,5 mL par jour ». Oui la
  règle sur la pompe, non la laisse en attente : sur l'écran, la page et la carte.

> **État : 0.4.0, pas encore essayé sur du vrai matériel.** Le firmware compile
> pour les deux cartes et sa logique est testée sur ordinateur avec une chambre
> simulée ; aucune pièce n'a encore été imprimée. Voir les limites dans le guide.

## La carte principale

![La carte principale](../img/main-board-3d.webp)

[**Liste des composants**](parts.fr.md) : tout ce qu'il faut acheter pour cette carte, par famille, avec les repères imprimés dessus.

[**Vue 3D à faire tourner**](../3d/main-board.html) : télécharger cette page et l'ouvrir dans un navigateur ; elle marche sans réseau (vues de dessus et de dessous, éclatée, dans le boîtier).

Tout sur une seule carte : la carte caméra s'enfiche dessous, l'écran, la molette, le chargeur et l'élévateur sont dessus. Les fichiers Gerber, la liste des composants et les pièces à imprimer sont dans [`pcb/`](../../pcb/README.md) et `cad/exports/power-board/`. Aucune carte n'a encore été fabriquée.

| | |
|---|---|
| ![case](../img/power-board-case.png) | ![below](../img/power-board-3d-below.png) |

## Guide

**[Le guide](guide.fr.md)** : le montage minimal (la chambre, une carte caméra
et un éclairage), puis chaque option séparément : contact de tiroir, écran,
boutons, batterie, son, LED d'état, carte mémoire ; le firmware, la première
configuration, l'usage quotidien et Home Assistant.

| | |
|---|---|
| ![Page de l'appareil](../img/page-choose.png) | ![Petit écran](../img/screen-096.png) ![Carte Lovelace](../img/card-timers.png) ![Plateau du haut](../img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Projets liés

Les projets ReefTech s'articulent entre eux : les intégrations font entrer votre matériel dans Home Assistant, la carte l'affiche et le pilote, et le secours le maintient en marche pendant une coupure. Chacun fonctionne aussi seul.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Projet</th>
    <th>Rôle</th>
    <th>Fonctionne avec</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Appareils Red Sea ReefBeat, pilotés en local sans cloud : ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun et ReefWave.<br />blueprint d'alertes pour les modes anormaux, les calibrations et les batteries faibles. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Pompes Aqua Medic via l'API cloud Gizwits : brasseurs EcoDrift et SmartDrift, pompes DC Runner de remontée et d'écumeur, pompes doseuses Reefdoser EVO 1, EVO 3 et EVO 5.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>Distributeurs de nourriture VSON via l'API cloud VSON : le distributeur WP8621 (nourrir, batterie, alerte réserve basse) et la détection générique de tout autre appareil VSON. Le WP8621 peut aussi fonctionner 100 % en local sous ESPHome.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Suivi du nettoyage et de l'usure du matériel que Home Assistant ne peut pas interroger : pompes de brassage, pompes de remontée, écumeurs, réacteurs, tout ce que vous entretenez à la main.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Vue graphique interactive de chaque appareil sur votre tableau de bord, et seul moyen d'éditer les programmes avancés. Lit les quatre intégrations ci-dessus via le contrat <code>reef_role</code> commun, sans configuration côté carte. Dessine aussi les flux d'énergie de reefbeatEnergyBackup. Sa carte aquarium donne vie à votre bac avec ha-reeftank-component.</td>
    <td>les quatre intégrations, et ha-reeftank-component pour l'aquarium</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>Une image vivante de votre bac sur le tableau de bord : votre photo, éclairée par vos vraies lampes, avec des poissons et des coraux animés, et vos appareils et entités dessus. Stocke les aquariums et leur population, enregistre les nourrissages.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Poissons, coraux et textures de la carte aquarium, téléchargés et tenus à jour par ha-reeftank-component.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(ce dépôt)</i></td>
    <td>🚧 <b>En cours de développement.</b> Une chambre imprimée en 3D et une caméra ESP32-S3 qui lisent à la place de l'œil les tests d'eau colorimétriques (nitrate, nitrite, iode…), seules ou depuis Home Assistant. Valeurs enregistrées dans ha-reeftank-component, avec leur tendance et la dose qu'une ReefDose, une Reefdoser EVO ou une pompe Chihiros en dosage assisté en déduit, appliquée après votre accord.</td>
    <td>ha-reeftank-component, et ha-reefbeat-component ou ha-aquamedic-component pour le dosage assisté (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>En cours de développement.</b> Un épurateur de CO₂ à recirculation (chaux sodée) imprimé en 3D : l'air du godet de l'écumeur repasse par la chaux sodée au lieu d'être rejeté dans la pièce. Avec son piège à eau et son suivi dans Home Assistant : usure de la chaux sodée vue par une caméra, débit d'air et niveau du piège, sa propre carte Lovelace et un blueprint pour les trois alertes.</td>
    <td>seul : sa carte Lovelace et son blueprint sont fournis</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Blueprints d'automatisation communs à tout l'écosystème : entretiens en retard trouvés via le contrat <code>reef_role</code>, appareils devenus injoignables, test périodique des chauffages et surveillance des relais. Huit langues.</td>
    <td>les quatre intégrations</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Secours sur batterie en cas de coupure. Pack 24V LiFePO₄ piloté par un Raspberry Pi, avec dégradation progressive de la vitesse des pompes selon l'état de charge.</td>
    <td>seul, ou avec ha-reefbeat-component et ha-reef-card</td>
  </tr>
</table>

L'ensemble est documenté sur la [page du projet ReefTech](https://elwinmage.github.io/reeftank/).

<!-- ecosystem:end -->

## Contenu du dépôt

```
cad/           les pièces imprimées : modèle FreeCAD, générateur, validation, STL/STEP   (cad/README.md)
esphome/       le firmware
  components/reef_colorimeter/   le composant ESPHome (C++), sa page (index.html)
  packages/    un YAML par carte et par option : écran, boutons, buzzer, haut-parleur, voix, LED,
               batterie, carte mémoire, contact de tiroir, MQTT, éclairage par MOSFET ou par relais
  voice/       les phrases parlées des paquets voix
  builds/      les images toutes prêtes des versions
  reef-colorimeter.yaml          configuration à copier et adapter
dist/          la carte Home Assistant
pcb/           carte principale (carte caméra, écran, molette, chargeur, 5 V, coupure, éclairage, buzzer) : projet KiCad, fichiers Gerber, liste des composants (pcb/README.md)
homeassistant/ blueprint : annoncer quelle fiole est prête
doc/           le guide en huit langues (doc/<langue>/), ses images et la vidéo (doc/img)
test/          tests sur ordinateur (chambre simulée) et tests navigateur de la page et de la carte
tools/         faux appareil pour le développement, copie du catalogue, images de la documentation,
               phrases parlées (make_voice.py), la vidéo (video/)
```

Les tests qu'il sait lire viennent de
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (les tests
d'eau qui ont une échelle de couleurs) ; une copie est intégrée, l'appareil la
met à jour une fois par jour quand il a du réseau.

## Licence

MIT, voir [LICENSE](../../LICENSE). Les polices DejaVu de `cad/fonts` et
`esphome/fonts` ont leur propre licence (`DejaVu-LICENSE.txt`).
