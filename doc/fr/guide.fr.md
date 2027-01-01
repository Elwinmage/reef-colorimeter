[← Retour à la page principale](README.fr.md)

[<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/>](../en/guide.md) <img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/>](../de/guide.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/>](../es/guide.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/>](../it/guide.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/>](../nl/guide.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/>](../pl/guide.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>](../pt/guide.pt.md)

# Colorimètre récifal : guide de montage, de configuration et d'utilisation

Le colorimètre lit les tests d'eau colorimétriques (nitrate, nitrite, iode...)
à la place de l'œil : la fiole est posée dans une chambre fermée, toujours
sous la même lumière, une caméra la photographie et compare sa couleur au
nuancier du kit, photographié une fois pour toutes.

> **État du projet.** Le logiciel est compilé pour les deux cartes et ses
> calculs sont testés sur ordinateur avec une chambre simulée, mais **rien n'a
> encore tourné sur une vraie carte**, et aucune pièce n'a été imprimée. Les
> premiers essais réels diront ce qu'il faut ajuster (voir *Limites connues*).

![Montage et utilisation du colorimètre, 2 minutes](../img/video-fr.webp)

**Vidéo (2 min) :** la chambre montée pièce par pièce, trois fioles lues, puis Home Assistant et le dosage assisté. Existe aussi [sous-titrée en anglais](../img/video-en.webp).

## 1. Trois façons de s'en servir

Le même firmware fait les trois, en même temps :

| | Ce qu'il faut | Comment |
|---|---|---|
| **Autonome** | un écran et 1 à 3 boutons | on choisit le test, on lance les minuteries et la mesure aux boutons, la valeur s'affiche |
| **Portable** | un téléphone | le boîtier ouvre son propre Wi-Fi et sert sa page : tout se fait depuis le navigateur, sans Home Assistant ni réseau |
| **Home Assistant** | l'intégration ESPHome | entités, actions, carte Lovelace ; les valeurs sont enregistrées dans reeftank |

Dans les trois cas les valeurs partent vers Home Assistant dès qu'il est
joignable ; sinon elles attendent dans le boîtier (jusqu'à 50) et partent à la
reconnexion, avec leur date. Sans réseau le boîtier n'a pas d'heure : la page
lui donne celle du téléphone quand on l'ouvre, et les valeurs mesurées avant
sont datées par leur ancienneté tant qu'il ne redémarre pas.

## 2. Le montage minimal

Le strict nécessaire pour mesurer : la chambre imprimée, une carte caméra et
un éclairage. Sans écran ni bouton, tout se pilote depuis la page du boîtier
(téléphone ou ordinateur) ou depuis Home Assistant. Tout le reste est une
option, à ajouter quand on veut (§3). Les références de toutes les pièces
sont réunies au §3.10.

| | Ce qu'il faut |
|---|---|
| Carte | une **Freenove ESP32-S3-WROOM CAM** ou une **Seeed XIAO ESP32S3 Sense**, alimentée par son câble USB |
| Éclairage | 20 cm de ruban LED **COB blanc 5 V**, CRI 90 ou plus, 4000 à 5000 K, 8 mm de large, à couper en quatre morceaux de 5 cm ; un MOSFET à niveau logique pour le commander (IRLZ44N, ou un module à double AOD4184) ; deux résistances, 220 Ω et 10 kΩ |
| Pièces imprimées | le capot `01`, le tiroir `02`, la plaque à fiole `03`, la plaque d'étalonnage de chaque marque de kit (`04` Red Sea, `05` Colombo), le diffuseur `06`, le chapeau `07`, le support de carte `08` et son pontet `12` |
| Petites fournitures | deux carrés de carton gris mat de 20 mm (les témoins de la plaque à fiole), de la colle, deux vis M3 x 8 autotaraudeuses (le pontet), deux bouts de filament de 1,75 mm (les pions de pose du support) |

**Montage.** Le capot se pose sur la table, le diffuseur dessus, le chapeau
par-dessus, avec l'éclairage collé à l'intérieur de son cadre. La carte se
monte dans son support, collé sur le couvercle (ci-dessous). Le tiroir
glisse par l'avant avec une plaque blanche. Impression, détails et cotes à
ajuster : [`cad/README.md`](../../cad/README.md).

**Le support de carte** (pièces `08` et `12`, pour la carte Freenove).

![Le support de carte](../img/board-holder.png)

*À gauche le support sur le couvercle, à droite la carte en place. 1 crochets
de l'antenne, 2 logement et siège de la caméra, 3 appuis du blindage et des
prises USB, 4 butées avant, 5 butées arrière, 6 plots du pontet, 7 pions de
pose, 8 pontet.*

![Le support de carte, en coupe](../img/board-holder-section.png)

*En coupe le long de la carte, antenne à gauche. 1 crochet, 2 caméra sur son
siège, 3 objectif dans le trou du couvercle, 4 blindage du module sur son
appui, 5 prise USB sur le sien, 6 lèvre du pontet sur le dos de la carte,
7 pion de pose. Le grand rectangle vert du fond est une rangée de broches.*

La carte se pose **caméra vers le bas, broches vers le haut**, prises USB vers
l'arrière. Le blindage de son module et ses deux prises USB reposent sur deux
appuis du support ; les soudures des broches ne touchent rien. La caméra,
libre au bout de sa nappe, descend dans un logement dont le fond est son
siège : c'est ce logement qui met l'objectif dans l'axe, pas la carte.

1. **Coller le support.** Son contour est gravé sur le couvercle, et deux
   trous borgnes de 2 mm y répondent à ceux du support : glissez-y deux bouts
   de filament de 1,75 mm, longs de 6 mm, ils tiennent le support à sa place
   pendant que la colle prend. Le logement de la caméra tombe sur le trou du
   couvercle.
2. **Présenter la carte en biais**, côté USB relevé d'environ 30 degrés, et
   la glisser dans sa longueur jusqu'à ce que l'antenne soit sous les deux
   crochets.
3. **Rabattre la carte.** La caméra entre dans son logement par le côté des
   prises USB (il est plus long de 1,8 mm de ce côté, pour cela) et la carte
   se pose entre ses quatre butées. Si la caméra, qui pend au bout de sa
   nappe, n'y va pas seule, guidez-la par le côté du support, qui est ouvert.
   La carte mémoire peut rester dans son lecteur.
4. **Visser le pontet** sur ses deux plots, sa lèvre sur le dos de la carte,
   entre les deux rangées de broches : deux vis M3 x 8, sans forcer. La lèvre
   touche la carte avant que les pieds ne touchent les plots, c'est le serrage
   qui tient la carte.

Pour sortir la carte : les deux vis, le pontet, puis on relève le côté USB ;
les fils peuvent rester branchés. Les prises USB restent libres sous le
pontet, et l'encoche du pont laisse passer un câble vers l'une ou l'autre.

Les boutons BOOT et RST de la carte, et ses LED, se retrouvent dessous, hors
d'atteinte. Flashez la carte avant de la monter, ou par la prise marquée
`USB-UART` au dos du circuit (lisible une fois la carte en place), qui en
principe la passe seule en mode flashage ; les mises à jour suivantes se font
par le Wi-Fi.

> **Deux cotes à vérifier avant d'imprimer.** La hauteur de la base carrée de
> la caméra (`cam_sq_h`, 2,5 mm, estimée sur photo) : le siège est 0,3 mm plus
> bas ; avec une base plus haute la carte reposerait sur la caméra, avec une
> base plus basse la caméra aurait du jeu. Et la hauteur du blindage et des
> prises USB au-dessus du circuit (`comp_h`, 3,2 mm) : posez la carte à plat
> sur une table, caméra écartée, les deux doivent toucher ensemble.

Laissée libre, la caméra est tenue par son logement sur trois côtés et par le
blindage au-dessus d'elle ; vers les prises USB il lui reste 1,8 mm. Un
morceau de double-face fin entre elle et le blindage supprime ce jeu :
collez-le au premier montage, la caméra dans son logement, pour qu'elle prenne
sa place.

Le XIAO n'a pas encore de support.

**Éclairage.** Quatre morceaux de ruban de 5 cm, coupés aux repères, un au
milieu de chaque paroi intérieure du cadre du chapeau, reliés en parallèle :
les `+` ensemble, les `-` ensemble. Inutile de faire le tour du cadre : pour un
ruban de 8 W par mètre, quatre morceaux consomment environ 0,3 A, le tour
complet 0,8 A (regardez la puissance par mètre du vôtre).

Pas de LED RGB adressables (WS2812, « NeoPixel ») pour cet éclairage. Leur
blanc est fait de trois bandes étroites, rouge, verte et bleue : la fiole et
le nuancier imprimé, faits pour se ressembler sous une lumière blanche
continue, ne s'y comparent plus aussi bien. Et leur gradation hache la
lumière, ce qui laisse des bandes sur les photos.

**Câblage.**

1. Le `+` des morceaux sur le 5 V.
2. Le `-` des morceaux sur le drain du MOSFET ; la source du MOSFET sur GND,
   le même GND que la carte.
3. La grille du MOSFET sur la broche d'éclairage (GPIO14 sur la Freenove,
   GPIO1 / D0 sur le XIAO) à travers la résistance de 220 Ω, et la 10 kΩ entre
   la grille et GND : elle garde la lumière éteinte pendant le démarrage.

Un module relais 5 V à la place du MOSFET marche aussi (paquet `light-relay`,
§3.5) ; et la carte d'alimentation de `pcb/` a son propre MOSFET.

Évitez les modules « IRF520 » : ce MOSFET est fait pour 10 V sur sa grille,
avec les 3,3 V de la carte il conduit mal. Gardez l'éclairage à 100 % :
gradée, une LED scintille et laisse des bandes sur les photos.

**Firmware.** Une image prête (§4), ou un YAML réduit à quatre paquets :

```yaml
packages:
  reef_colorimeter:
    url: https://github.com/Elwinmage/reef-colorimeter
    ref: main
    files:
      - esphome/packages/source-github.yaml
      - esphome/packages/core.yaml
      - esphome/packages/light.yaml
      - esphome/packages/board-freenove-s3-cam.yaml   # ou board-xiao-s3-sense.yaml
```

**Ce qu'on obtient.** La page du boîtier fait tout : réglage du poste,
étalonnage, minuteries, mesure, historique (§5 et §6). Home Assistant reçoit
les valeurs, avec ses entités et sa carte Lovelace (§7). Ce qui manque sans
option : se passer du téléphone (écran et boutons), entendre la fin d'une
minuterie (son), s'éloigner d'une prise (batterie).

## 3. Les options

Chaque option s'ajoute seule : un paquet ESPHome (une ligne dans le YAML),
quelques fils, et pour celles qui se voient une pièce ou une option de la CAO.

| Option | Ce qu'elle apporte | Matériel | Paquet ESPHome | CAO |
|---|---|---|---|---|
| [Détection de fermeture](#31-détection-de-fermeture-du-tiroir) | pas de mesure tiroir ouvert ; la mesure part quand on le ferme | un ILS et un aimant | `sled-switch` | logements dans le capot et le tiroir (`sled_switch`) |
| [Écran](#33-écran) | lire le test et la valeur sur le boîtier | OLED I2C 0,96", 0,91" ou 1,3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | pont `09` et panneau `10` (`deck_screen`) |
| [Boutons](#34-boutons) | choisir le test, lancer minuteries et mesure sans téléphone | 1 à 3 poussoirs, ou une molette | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | panneau `10` (`deck_buttons`) |
| [Batterie](#35-batterie-et-recharge) | se passer de prise | accu LiPo 1S, chargeur, élévateur 5 V | `battery` | bac `11` et prise de charge (`deck_battery`) |
| [Son](#36-son--bip-ou-voix) | entendre la fin d'une minuterie | buzzer passif, ou ampli I2S et haut-parleur | `buzzer`, `speaker`, `voice-fr`, `voice-en` | pont `09` (`deck_sound`) |
| [LED d'état](#37-led-détat) | l'état d'un coup d'œil | une LED RGB adressable | `led-rgb` | panneau `10` (`deck_leds`) |
| [Carte mémoire](#38-carte-mémoire) | garder les photos d'étalonnage et les dernières mesures | une micro-SD | `sd-card-freenove`, `sd-card-xiao` | |

Les options de la CAO (`sled_switch`, `deck_...`) se choisissent en lançant le
script qui génère les pièces, voir [`cad/README.md`](../../cad/README.md).
Les fichiers fournis sont ceux des valeurs par défaut : contact de tiroir,
écran 0,96", trois boutons, une LED, buzzer, batterie.

### 3.1 Détection de fermeture du tiroir

Un contact sait si le tiroir est poussé à fond. Tiroir ouvert, la mesure est
refusée ; à la fermeture, si une fiole attendait sur sa minuterie, la mesure
part toute seule (réglage *Mesure à la fermeture du tiroir* : jamais, si une
fiole est prête, à chaque fermeture).

![Contact de tiroir](../img/sled-switch.png)

*Le boîtier vu de l'arrière et du dessous. 1 : l'ILS dans sa poche. 2 : la
saignée de ses fils. 3 : l'aimant sous le plancher du tiroir.*

**Matériel** : un ILS (interrupteur à lame souple) en ampoule de verre de
2 x 14 mm, normalement ouvert, de sensibilité 10-15 AT : la référence courante
est MKA-14103, vendue par lots ; chez Littelfuse, FLEX-14-10-15, aux pattes
plus souples. Un aimant néodyme en disque de 10 x 2 mm ; deux fils fins.

**Pose.**

1. L'aimant se colle dans la poche ronde sous le plancher du tiroir, au bord
   arrière. Il ne doit pas dépasser : le tiroir glisse sur la table.
2. L'ILS se loge debout dans la poche de la paroi arrière du capot. Elle est
   ouverte vers l'extérieur et fermée côté chambre : la paroi reste étanche à
   la lumière. Coupez les pattes à 3 mm et soudez un fil à chacune : le verre
   se place au milieu de la poche, qui laisse cette place à chaque bout. Le
   fil de la patte du bas remonte par-dessus le verre. Ne pliez jamais une
   patte au ras du verre (tenez-la à la pince entre le verre et le pli) :
   l'ampoule se fend.
3. Les deux fils montent dans la saignée, sur le capot puis sur le chapeau,
   passent sous la jupe du pont et arrivent sur le couvercle. Un adhésif noir
   par-dessus les tient.
4. Un fil va sur la broche du contact, l'autre sur GND.

**Avant de coller**, vérifiez au multimètre (en continuité) que le contact se
ferme tiroir poussé et s'ouvre quand on le tire d'un ou deux centimètres. S'il ne se
ferme pas, descendez l'ILS au fond de sa poche, ou prenez un aimant plus gros
(`mag_d`).

Le contact dit que le tiroir est poussé, pas qu'il est fermé au millimètre :
d'après le calcul il se ferme quelques millimètres avant la butée. S'il reste
fermé trop loin, un ILS moins sensible (15-20 AT) resserre cette marge.

**Broche** : par défaut celle du bouton C (GPIO42 sur la Freenove, GPIO4 sur
le XIAO), donc deux boutons au plus avec le contact. Une autre broche libre se
donne par `sled_pin`. Pas GPIO0 : un contact fermé à la mise sous tension
empêcherait la carte de démarrer.

**CAO** : `sled_switch` = 1 (par défaut) creuse la poche de l'ILS, la saignée
et la poche de l'aimant ; 0 laisse le capot et le tiroir lisses. Les cotes
suivent vos pièces : `reed_l`, `reed_w`, `reed_depth` pour l'ILS, `mag_d`,
`mag_t` pour l'aimant, `sw_off` pour déplacer l'ensemble le long de la paroi.
Un micro-rupteur fait aussi l'affaire côté firmware, mais rien n'est dessiné
pour lui.

> La position de l'aimant par rapport à l'ILS est calculée (l'aimant est 7 mm
> devant l'ILS et 3,5 mm sous le bas de sa poche), pas essayée : d'où la
> vérification au multimètre. Un aimant de 8 x 2 mm est plus près de la limite.

### 3.2 Le pont supérieur

L'écran, les boutons, la LED et le son se montent sur le **pont** (`09`), un
capot posé sur le couvercle par-dessus l'électronique, et sur son **panneau**
(`10`), vissé dessus. Le pont cache aussi la batterie. Sans lui, la carte
reste simplement à l'air dans son support.

![Le pont, éclaté](../img/top-deck-exploded.png)

Rien à coller : le pont tient par sa jupe autour du chapeau, le panneau par
quatre vis M3 x 8 autotaraudeuses. Tout se câble sur le panneau, à plat sur la
table, avant de le visser. Seize panneaux sont prêts à imprimer dans
`cad/exports/stl/panels/` : chaque écran (aucun, 0,96", 0,91", 1,3") avec 0 à 3
boutons. Mesurez votre module d'écran avant d'imprimer : les cartes de ces
petits écrans diffèrent d'un fabricant à l'autre.
Quatre autres portent la molette au lieu des boutons (`panel_*_knob.stl`).

### 3.3 Écran

Un petit écran OLED I2C affiche le test choisi, les minuteries et la valeur.

![Écran 0,96"](../img/screen-096.png)

| Module | Paquet | CAO |
|---|---|---|
| 0,96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0,91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1,3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Câblage** : VCC sur 3V3, GND, SDA et SCL (GPIO21 / GPIO47 sur la Freenove,
GPIO5 / GPIO6 sur le XIAO).

**CAO** : la carte de l'écran 0,96" se visse sous la fenêtre par ses quatre
trous (entraxe 20 x 22 mm) sur quatre plots de la hauteur de son verre, avec
des vis autotaraudeuses M2 x 4 : le verre vient contre le panneau. Les autres
écrans se posent dans un petit cadre sous la fenêtre, deux points de colle les
tiennent.

### 3.4 Boutons

Un, deux ou trois boutons, ou une molette, pour tout faire sans téléphone :
choisir le test, lancer une minuterie, mesurer. Ce que fait chaque appui est
au §6.

**Matériel** : des poussoirs câblés entre leur broche et GND (la résistance
de rappel est interne). Des interrupteurs de clavier mécanique (type Cherry
MX) sont une bonne solution : ils se clipsent dans le panneau et reçoivent un
capuchon. Des poussoirs ronds de façade de 12 mm conviennent aussi
(`deck_button_type` = 2). La molette est un encodeur rotatif à poussoir (EC11,
KY-040), à la place des boutons.

**La molette sur le panneau** (`deck_button_type` = 3, par défaut) : son canon
passe dans un trou de 7,4 mm et son écrou la serre par-dessus. Dessous, un
anneau peu profond reçoit son petit ergot anti-rotation quel que soit le sens
où elle est tournée (`enc_lug_r`, à 6 mm de l'axe : vérifiez sur la vôtre, ou
coupez l'ergot et mettez `enc_lug_depth` = 0). Son corps descend de 12 mm sous
le panneau, sans rien toucher dans le pont.

![Panneau avec l'écran et la molette, vu de dessous](../img/panel-knob.png)

*Vu de dessous. 1 plots de la carte de l'écran, 2 carte de l'écran, 3 molette,
4 anneau de son ergot autour du trou de son canon.*

**Câblage de la molette.** Un EC11 nu a trois broches d'un côté et deux de
l'autre. Des trois, celle du milieu (C) va à GND et les deux autres (A, B)
aux broches du tableau ; les deux broches de l'autre côté sont le poussoir,
l'une à GND et l'autre à la broche du bouton A. Aucune résistance : les
rappels sont internes. Sur un module KY-040 : `CLK` est A, `DT` est B, `SW` le
poussoir, `GND` à GND, et `+` au 3,3 V, jamais au 5 V (ses résistances de
rappel mettraient du 5 V sur les broches de l'ESP32) ; `+` peut aussi rester
en l'air.

Un cran doit faire avancer d'un test. Si un cran saute un test, ou ne fait
rien une fois sur deux, réglez `encoder_resolution` : `"1"` (la valeur par
défaut) pour l'EC11 courant à 20 crans et 20 impulsions par tour et pour le
KY-040, `"2"` pour l'EC11 à 30 crans et 15 impulsions. Si la liste défile à
l'envers, inversez les fils A et B (ou `encoder_a_pin` et `encoder_b_pin`).

| | Freenove | XIAO | Paquet |
|---|---|---|---|
| Bouton A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Molette A / B (son poussoir est le bouton A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

Pour un premier essai sur la Freenove sans rien souder, la carte sur la table :
`button_a_pin: GPIO0` (le bouton BOOT de la carte) avec `buttons-1`. Une fois
la carte dans son support, ce bouton est dessous.

Un mini clavier USB à 3 touches du commerce ne convient pas : c'est un clavier
USB, et le firmware ne sait pas lire un clavier USB. Trois interrupteurs de
clavier câblés directement donnent le même confort.

**CAO** : `deck_buttons` (0 à 3) et `deck_button_type`.

### 3.5 Batterie et recharge

Sur batterie, le boîtier se pose n'importe où. Le paquet `battery` donne le
niveau de l'accu et inclut la mise en veille (paquet `sleep`) : le boîtier
s'endort après 5 minutes sans activité (`sleep_after`, modifiable dans le menu,
*Settings > Sleep after*, ou sur la page), quand on choisit *Power off* dans le
menu, et quand l'accu est vide (`battery_empty`, 3,35 V). Le bouton A (le
poussoir de la molette) le réveille : il faut donc au moins un bouton ou la
molette, sur une broche RTC (GPIO0 à GPIO21). De lui-même, il ne s'endort
jamais pendant une mesure, une minuterie, une fiole qui attend, une question à
l'écran ou avec le menu ouvert. *Power off* l'endort quand même, après
confirmation : les minuteries en cours sont perdues, comme à chaque
redémarrage. Le paquet `sleep` seul donne la mise en veille sans la mesure de
l'accu.

En veille, l'ESP32-S3 consomme une dizaine de µA et l'écran est éteint, mais ce
qui reste alimenté continue de consommer : la LED d'alimentation de la carte,
celle d'un module relais, l'élévateur, le régulateur de l'écran (quelques mA en
tout). Pour un boîtier rangé plusieurs semaines, coupez l'accu par un
interrupteur.

![Sous le pont](../img/top-deck-inside.png)

*Le pont ouvert : l'accu dans son bac, le chargeur derrière, sa prise USB-C
dans la paroi arrière, l'élévateur devant la carte caméra, le relais à droite.*

**L'accu** : un LiPo plat à un élément (3,7 V). Le bac est prévu pour un
103450 (52 x 35 x 10 mm, environ 2000 mAh) ; `batt_l` et `batt_w` l'adaptent
à un autre.

**Avec la carte Freenove**, qui n'a pas de chargeur, il faut deux modules :

- un **chargeur TP4056 en USB-C, avec protection** (28 x 17,5 mm) ;
- un **élévateur 5 V** : un MT3608, ou un élévateur à sortie 5 V fixe d'au
  moins 1 A.

Câblage :

1. l'accu sur `B+` et `B-` du chargeur ;
2. `OUT+` et `OUT-` du chargeur sur l'entrée de l'élévateur ;
3. la sortie de l'élévateur sur `5V` et `GND` de la carte, et sur le ruban LED ;
4. pour le niveau : deux résistances de 100 kΩ en série entre `B+` et GND,
   leur point milieu sur GPIO2.

> **Réglez le MT3608 avant de brancher la carte.** Sa sortie est réglable et
> peut monter à 28 V : tournez sa vis au multimètre jusqu'à lire 5,0 à 5,1 V,
> puis seulement branchez. Un élévateur à sortie fixe évite ce réglage.

À éviter : les modules « power bank » à puce IP5306. Ils coupent leur sortie
quand on leur demande moins de 50 mA pendant une trentaine de secondes : en
veille, le boîtier perdrait son alimentation et le bouton A ne le réveillerait
plus.

**Où tout se place.** Avec la Freenove, les modules ont chacun leur pièce
collée sur le couvercle, dans un contour gravé, et une goulotte les relie
(`deck_power` = 1, par défaut) :

![L'alimentation sur le couvercle, vue de dessus](../img/power-layout.png)

*Vu de dessus, le pont enlevé. 1 prise USB-C (celle du chargeur),
2 chargeur, 3 accu, 4 élévateur, 5 relais de l'éclairage, 6 goulotte, 7 trou
des fils du ruban LED, 8 carte caméra. Orange : côté accu (3,7 V) ; rouge :
5 V ; jaune : ruban LED ; bleu pointillé : commande du relais. Chaque couleur
est une paire de fils (`+` et GND), sauf la commande.*

![La même chose en perspective](../img/power-modules.png)

- **Prise USB-C** : celle du chargeur lui-même. Elle dépasse un peu de la face
  arrière du chapeau, dans une encoche du pont ouverte par le bas : le pont
  s'enlève sans y toucher. Tout s'alimente et se recharge par elle.
  (`usbc_panel` = 1 remet une prise de façade dans une pièce à elle, `13`,
  câblée sur `IN+` / `IN-` du chargeur.)
- **Chargeur** : dans son logement derrière l'accu, prise vers l'arrière.
- **Élévateur MT3608** (`14`, 30 x 17,5 mm) : dans un cadre devant la carte
  caméra, sous le panneau. Son entrée (`VIN`, le bout de sa propre prise
  USB-C, qui reste inutilisée) à gauche, vers le chargeur ; sa sortie à
  droite ; son potentiomètre vers l'arrière.
- **Relais** (`15`) : à droite de la carte caméra, broches `S + -` vers
  l'avant, bornier à vis vers l'arrière. Pour une carte percée aux quatre coins
  (relais JQC3F, `relay_holes` = 4) : quatre plots, un ergot dans chaque trou ;
  une goutte de colle chaude la tient pour de bon. Ses cotes viennent d'une
  photo (26 x 34 mm, trous à 3 mm des bords) : **mesurez la carte** avant
  d'imprimer la pièce `15` (`relay_w`, `relay_l`, `relay_hole_edge`). La carte
  fine à optocoupleur et deux trous, c'est `relay_holes` = 2.
- **Goulotte** (`16`) : une seule pièce, de derrière l'accu jusqu'à
  l'élévateur puis au relais. Des languettes retiennent les fils ; ils en
  sortent par-dessus la paroi là où il faut.
- **Fils du ruban LED** : ils montent par un trou de 6 mm dans le couvercle,
  juste derrière le bornier du relais (`led_cable` = 1), au lieu de sortir par
  l'arrière du chapeau.
- **Buzzer** : dans sa bague sous le pont, à 20 mm du bord droit : il passe
  3 mm au-dessus du relais.

**Câblage** (les couleurs du dessin) :

1. rien à câbler pour l'USB : la prise du chargeur sert de prise ;
2. accu sur `B+` / `B-` ;
3. `OUT+` / `OUT-` du chargeur sur `VIN+` / `VIN-` de l'élévateur, par la
   goulotte ;
4. `OUT+` / `OUT-` de l'élévateur (réglé à 5,0-5,1 V avant de rien brancher)
   sur `5V` et `GND` de la carte, par la goulotte (ces deux broches sont au
   bout de la rangée de gauche, côté USB) ; et sur `+` / `-` du relais, et sur
   son contact `COM` ;
5. contact `NO` du relais sur le `+` du ruban ; le `-` du ruban à GND ;
6. `S` du relais sur la broche de l'éclairage (GPIO14 sur la Freenove) ;
7. pont diviseur de l'accu sur GPIO2, comme plus haut.

> **Avec une prise de façade** (`usbc_panel` = 1), si rien ne se passe avec un
> chargeur USB-C et un câble C-C, il manque à la prise les résistances qui
> annoncent un appareil au chargeur : prenez un câble A-C, qui marche toujours.

**Relais au lieu du MOSFET.** Un relais ne fait que tout ou rien, et il
claque à chaque photo ; sa bobine tire environ 70 mA tant que la lumière est
allumée. Dans le YAML, le paquet `light-relay` remplace `light`. La plupart de
ces cartes collent quand leur entrée est à l'état haut ; si la vôtre colle à
l'état bas, mettez `light_relay_inverted: "true"` et vérifiez qu'elle relâche
bien avec la broche à 3,3 V : certaines cartes 5 V restent collées, il leur
faut alors un transistor.

**Votre buzzer de 12 x 8,5 mm** est très probablement un buzzer passif
électromagnétique « 12085 » de 16 Ω : il lui faut un transistor (un S8050 ou un
2N2222, 1 kΩ dans la base, une diode 1N4148 aux bornes du buzzer), pas la
broche en direct.

**La carte principale** (`deck_power` = 2) réunit tout sur une seule carte de
100 x 100 mm, dans [`pcb/`](../../pcb/README.md) : chargeur, élévateur,
coupure d'alimentation (presque aucune consommation à l'arrêt), éclairage,
buzzer, ainsi que l'écran et la molette, juste sous le panneau. Tout se soude
au fer ; le chargeur et l'élévateur restent les modules TP4056 et MT3608
USB-C, soudés sur des broches. La carte caméra s'enfiche dessous, et
l'ensemble se visse sur six plots (`17`). Seuls l'accu et le ruban LED se
câblent, chacun sur son connecteur. Réglez l'élévateur sur 5,2 V avant de le
souder, et vérifiez la polarité de la prise de l'accu.

[**Liste des composants**](parts.fr.md)

![La carte principale dans le boîtier](../img/power-board-case.png)

Firmware : `main-board` remplace `battery`, `sleep`, `power-latch` et `light`
(retirez-les, ainsi que `light-relay`). Le niveau de l'accu s'affiche en haut à
droite de l'écran, dans *Settings > System*, dans Home Assistant et sur la
carte ; avec `led-rgb`, la LED le donne au démarrage (vert, orange, rouge, blanc
sur USB), puis clignote en rouge quand l'accu est presque vide. C'est une
estimation. Imprimez `09`, `10`, `11` et `17` depuis
`cad/exports/power-board/` ; un chapeau déjà imprimé peut rester, seuls ses
repères gravés changent. Les fichiers Gerber et la liste des composants sont
prêts, mais aucune carte n'a encore été fabriquée : voir
[`pcb/README.md`](../../pcb/README.md).

**Avec le XIAO**, pas de module : la carte a son chargeur. L'accu se soude sur
les pastilles `BAT+` et `BAT-` sous la carte, et se recharge par la prise USB-C
de la carte, lentement (environ 100 mA : une vingtaine d'heures pour 2000 mAh,
un accu de 500 à 1000 mAh suffit). Mais sur accu le XIAO ne fournit plus de
5 V : l'éclairage a besoin de son élévateur 5 V, entre `BAT+` et le `+` du
ruban (réglé avant, comme ci-dessus). Le pont diviseur reste nécessaire pour
le niveau, sur GPIO9 (D10) ; avec la carte mémoire, cette broche est prise :
donnez-en une autre par `battery_pin`.

Sans pont diviseur, le niveau affiché n'a pas de sens, mais la mise en veille
fonctionne.

**CAO** : `deck_battery` = 1 (par défaut) donne le bac de l'accu, le logement
de la carte du chargeur (`chg_board_l`, `chg_board_w`) et l'encoche de sa prise
à l'arrière du pont ; 2 donne le bac seul, pour le XIAO ; 0 rien. Le bac (`11`)
se colle sur le couvercle, dans son contour gravé. La carte du chargeur se
glisse derrière l'accu, prise vers l'arrière ; les fils de l'accu passent par
l'ouverture de la cloison qui les sépare, ceux qui vont vers la carte par-dessus
le muret de droite, abaissé à cet endroit. L'élévateur se fixe au double-face à
côté. Aucun interrupteur général n'est prévu.

### 3.6 Son : bip ou voix

- **Buzzer passif** (piézo sans oscillateur), paquet `buzzer` : il bipe à la
  fin d'une minuterie, aux rappels et à chaque résultat. GPIO3 sur la
  Freenove, GPIO43 (D6) sur le XIAO.
- **Haut-parleur**, paquet `speaker`, à la place du buzzer : un ampli I2S
  MAX98357A et un petit haut-parleur (4 ou 8 ohms, 28 mm). Le boîtier devient
  un lecteur multimédia de Home Assistant, qui peut lui faire dire « Iode prêt
  pour la mesure » (§7).
- **Voix sans Home Assistant**, paquets `voice-fr` et `voice-en` : le même
  haut-parleur, avec des phrases enregistrées dans le firmware.

Buzzer et haut-parleur, c'est l'un ou l'autre. Sur la Freenove, l'ampli
utilise les broches du lecteur de carte mémoire : haut-parleur **ou** carte.

**CAO** : `deck_sound` = 1 (buzzer de 12 mm) ou 2 (haut-parleur de 28 mm) : un
anneau sous le dessus du pont, derrière des trous.

### 3.7 LED d'état

Une LED RGB adressable dit l'état de loin (les couleurs sont au §6), paquet
`led-rgb`. La Freenove en a une sur la carte (GPIO48), mais elle est cachée
sous le pont : pour la voir, câblez-en une dans le trou du panneau. Sur le
XIAO : GPIO44 (D7).

Le trou du panneau fait 5,2 mm (`led_d`) : il est prévu pour une LED
adressable **traversante de 5 mm** (PL9823, APA106), qui s'y enfile par
dessous. Un pixel WS2812B sur sa petite carte ronde (10 mm environ), collé
sous le trou, convient aussi. Une barrette de 8 LED (51 x 10 mm) est trop
longue pour le panneau par défaut : il reste 22 mm entre l'écran et le
troisième bouton.

**Câblage** : 5 V, GND, et l'entrée de données (DIN) sur la broche.

**Ordre des couleurs** : `rgb_led_order: RGB` pour une LED traversante de
5 mm ; `GRB`, la valeur par défaut, pour un WS2812. Avec le mauvais ordre le
rouge et le vert sont échangés : un résultat `ok` s'allumerait en rouge.

**CAO** : `deck_leds` = 0, 1 ou 3 trous.

### 3.8 Carte mémoire

Avec une carte micro-SD (FAT32), le boîtier garde les photos de chaque
étalonnage et les dernières mesures de chaque test (§6). Sur la Freenove elle
va dans le lecteur de la carte (paquet `sd-card-freenove`) ; sur le XIAO, dans
celui de la carte d'extension du Sense (paquet `sd-card-xiao`).

### 3.9 Broches et incompatibilités

Broches par défaut ; chacune se change par une substitution (`light_pin`,
`button_a_pin`, `sled_pin`, `battery_pin`...), voir le §4.

| Fonction | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Éclairage (commande) | GPIO14 | GPIO1 (D0) |
| Écran SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Bouton A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Molette A / B (poussoir = bouton A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Contact de tiroir | GPIO42 (la broche du bouton C) | GPIO4 (la broche du bouton C) |
| Buzzer | GPIO3 | GPIO43 (D6) |
| LED RGB | GPIO48 (celle de la carte) | GPIO44 (D7) |
| Mesure batterie | GPIO2 | GPIO9 (D10) |
| Ampli I2S LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Carte mémoire | lecteur de la carte : GPIO38 / 39 / 40 | carte d'extension : GPIO7 / 8 / 9 / 21 |

Ce qui ne va pas ensemble :

- contact de tiroir et troisième bouton (même broche), sauf à donner une
  autre broche au contact ;
- contact de tiroir et molette : la voie B de la molette est sur cette même
  broche. Donnez-en une autre au contact de tiroir avec `sled_pin`, par
  exemple celle de la mesure de batterie quand le niveau de batterie n'est
  pas mesuré (GPIO2 sur la Freenove ; GPIO9 sur le XIAO, que la carte mémoire
  prend aussi) ;
- buzzer et haut-parleur ;
- sur la Freenove, haut-parleur et carte mémoire (mêmes broches) ;
- sur le XIAO, la carte mémoire prend D8 à D10 : ni haut-parleur, ni mesure
  de batterie sur ces broches.

ESPHome signale que GPIO3 (le buzzer de la Freenove) est une broche de
démarrage : sans conséquence pour une sortie au repos à l'état bas.

### 3.10 Liste du matériel, avec les références

Pour la carte principale (`deck_power` = 2), voir sa propre liste : [**Liste des composants**](parts.fr.md).

Références relevées en décembre 2026. Les pièces sans marque (écrans, modules
de charge, rubans) changent d'un vendeur à l'autre : vérifiez leurs cotes
avant d'imprimer. Aucune n'a encore été essayée avec le boîtier.

**Montage minimal**

| Pièce | Référence | Qté | Remarques |
|---|---|---|---|
| Carte caméra | Freenove ESP32-S3-WROOM CAM, réf. **FNK0085** ; ou Seeed Studio XIAO ESP32S3 Sense, réf. **113991115** | 1 | La variante 16 Mo de la Freenove (FNK0085B) convient aussi. Le XIAO Sense est livré avec sa carte caméra et micro-SD ; son capteur est un OV2640 ou un OV3660 selon les lots |
| Ruban LED | ruban COB (« FCOB ») blanc **5 V**, 320 LED/m, CRI 90 ou plus, 4000 K, 8 mm de large ; par exemple SuperLightingLED FSLDRCOB-5V | 20 cm | quatre morceaux de 5 cm |
| MOSFET | **IRLZ44N** (boîtier TO-220) ; ou un module prêt à câbler « double AOD4184 » (34 x 17 mm), qui se commande en 3,3 V | 1 | pas de module IRF520 |
| Résistances | 220 Ω et 10 kΩ, 1/4 W | 1 + 1 | avec l'IRLZ44N |
| Témoins gris | carte gris neutre 18 % (charte de photographe) | 2 carrés de 20 mm | |
| Filament | noir mat pour le capot, le tiroir et le chapeau ; blanc mat pour les plaques ; naturel ou blanc pour le diffuseur de 0,8 mm | | PLA ou PETG |
| Alimentation | chargeur USB 5 V, 1 A ou plus, et son câble USB-C | 1 | |
| Support de carte | vis M3 x 8 autotaraudeuses ; filament de 1,75 mm | 2 vis, 2 bouts de 6 mm | le pontet de la carte Freenove ; les pions de pose du support |

**Options**

| Option | Pièce | Référence | Qté |
|---|---|---|---|
| Détection de fermeture | ILS | **MKA-14103**, classe 10-15 AT ; ou Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | aimant | néodyme N35, disque de 10 x 2 mm | 1 |
| Pont | vis du panneau | M3 x 8 autotaraudeuses | 4 |
| Écran | module OLED I2C à 4 broches | 0,96" SSD1306 128x64 ; ou 0,91" SSD1306 128x32 ; ou 1,3" SH1106 128x64 | 1 |
| Boutons | interrupteurs de clavier | Cherry MX ou compatibles (Gateron, Kailh), à monter sur plaque, avec leurs capuchons | 1 à 3 |
| | ou poussoirs ronds | **PBS-33B** (perçage de 12 mm) | 1 à 3 |
| | ou molette | encodeur EC11, ou module KY-040 (serré sur le panneau par son écrou, `deck_button_type` = 3) | 1 |
| Batterie | accu | LiPo **103450**, 3,7 V, 2000 mAh, avec circuit de protection ; par exemple Jauch LP103450JH+PCM+PTC | 1 |
| | chargeur (Freenove) | **module TP4056 USB-C avec protection** (puces TC4056A et DW01A), 28 x 17,5 mm : sa prise est celle du boîtier | 1 |
| | élévateur 5 V | module **MT3608** à entrée USB-C, 30 x 17,5 mm (à régler), ou élévateur 5 V fixe de 1 A ou plus | 1 |
| | prise de façade | prise **USB-C femelle à clipser, 2 fils** (trou de 13,5 x 5,45 mm, collerette de 17,7 x 9,4 mm) (seulement avec `usbc_panel` = 1) | 1 |
| | à la place du MOSFET | **carte relais 5 V, 1 voie**, percée aux quatre coins (relais JQC3F-05VDC-C, broches S + -) ; ou la fine à optocoupleur (SRD-05VDC-SL-C, 35,2 x 16,2 mm, broches V G T, `relay_holes` = 2) | 1 |
| | pont diviseur | résistances de 100 kΩ | 2 |
| Son | buzzer | TDK **PS1240P02BT** : piézo passif de 12,2 x 6,5 mm, à brancher directement sur la broche | 1 |
| | ou buzzer « 12085 » | buzzer passif électromagnétique de 12 x 8,5 mm, avec un transistor S8050 ou 2N2222, 1 kΩ et une diode 1N4148 | 1 |
| | ou ampli et haut-parleur | ampli I2S **MAX98357A** (Adafruit 3006) et haut-parleur de 28 mm, 8 Ω, 2 W | 1 + 1 |
| LED d'état | LED adressable de 5 mm | **PL9823-F5** ou **APA106-F5** (avec `rgb_led_order: RGB`) | 1 |
| Carte mémoire | micro-SD | 32 Go au plus, formatée en FAT32 | 1 |

Deux pièges : les buzzers passifs électromagnétiques de 16 Ω (souvent
marqués « 12085 ») consomment trop pour une broche, il leur faut un
transistor ; et un accu sans circuit de protection ne doit pas être utilisé.

## 4. Installer le firmware

**Le plus simple : une image prête.** Les versions publiées contiennent quatre
images (`freenove-oled096`, `freenove-oled091`, `xiao-oled096`,
`xiao-oled091`), chacune avec écran, 3 boutons et buzzer (plus la LED d'état
et la carte mémoire sur la Freenove). Ce qui n'est pas câblé est simplement ignoré.

1. Branchez la carte en USB et ouvrez <https://web.esphome.io> (Chrome ou
   Edge) : *Connect*, puis *Install*, et choisissez le fichier
   `reef-colorimeter-<image>.factory.bin`.
2. Donnez-lui votre Wi-Fi depuis la même page, ou passez l'étape : le boîtier
   ouvre alors son point d'accès `reef-colorimeter-xxxxxx`, et sa page est sur
   <http://192.168.4.1>.
3. Home Assistant le découvre (intégration ESPHome). Le tableau de bord
   ESPHome propose de l'*adopter* : il écrit alors le YAML ci-dessous.

**À la carte : votre YAML.** Copiez [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
dans votre dossier ESPHome et gardez les lignes des options câblées :

```yaml
substitutions:
  name: reef-colorimeter
  aquarium: "Mon récif"        # aquarium de reeftank qui reçoit les valeurs
  button_a_pin: GPIO0          # seulement si vos broches diffèrent

packages:
  reef_colorimeter:
    url: https://github.com/Elwinmage/reef-colorimeter
    ref: main
    files:
      - esphome/packages/source-github.yaml
      - esphome/packages/core.yaml
      - esphome/packages/light.yaml
      - esphome/packages/board-freenove-s3-cam.yaml
      - esphome/packages/screen-ssd1306-096.yaml
      - esphome/packages/buttons-3.yaml
      - esphome/packages/buzzer.yaml
      - esphome/packages/led-rgb.yaml
```

Les paquets des options sont décrits au §3. Chacun est un fichier court et
commenté de `esphome/packages/` : ouvrez celui d'une option pour voir ce
qu'elle fait et le changer (mélodies, délais des appuis, couleurs de la
LED...).

## 5. Première mise en service

Ouvrez la page du boîtier : `http://<adresse IP>/` (ou `http://192.168.4.1`
sur son point d'accès).

**Poste** (une seule fois). Glissez la plaque blanche à fiole dans la chambre.
*Prendre une photo*, puis placez sur l'image : le cercle de la fiole, la zone blanche, et
les pastilles de référence (les témoins gris). *Régler l'exposition* cherche
le réglage de caméra qui met la zone blanche au bon niveau, puis le fige :
toutes les photos suivantes sont prises avec. *Enregistrer*.
*Effacer l'exposition* l'oublie, pour recommencer.

**Étalonnage** (une fois par test, à refaire environ une fois par an ou si la
lumière a changé).

1. Choisissez le test. Glissez la plaque d'étalonnage avec le nuancier du kit,
   *Photographier la carte*.
2. Calez le cadre sur la carte : les pastilles du nuancier se placent toutes
   seules d'après le catalogue ; corrigez à la souris si besoin. *Lire les
   couleurs*.
3. Remettez la plaque à fiole **vide**, *Valider avec la plaque fiole* : les
   pastilles de référence sont lues, l'étalonnage est complet.
4. Facultatif : des fioles de valeur connue (eau osmosée + réactifs = 0, un
   étalon) remplacent avantageusement le nuancier imprimé.

**Réglages.** L'aquarium de reeftank, l'envoi automatique, les temps de
réaction, les rappels, les sons. Les boutons et le petit écran y sont aussi
reproduits, pour les essayer avant de les câbler.

![Étalonnage](../img/page-calibration.png)

## 6. Au quotidien

### Les minuteries de réaction

Chaque test a son temps d'attente entre le dernier réactif et la lecture (il
vient du catalogue ; vous pouvez mettre le vôtre dans *Réglages*). Lancez la
minuterie d'un test au moment où vous ajoutez son dernier réactif. Plusieurs
minuteries tournent en même temps :

> Je prépare l'iode (20 min) et je lance sa minuterie. Une minute plus tard je
> prépare le nitrate (9 min) et je lance la sienne. À 10 min le boîtier
> sonne : **NO3 prêt**. Je le passe dans la chambre. À 20 min : **I prêt**.

Quand une réaction est finie, le boîtier bipe, la LED clignote en jaune,
l'écran et la carte affichent le test prêt et le sélectionnent : il n'y a plus
qu'à glisser la fiole et lancer la mesure. Sans lecture, il rappelle toutes les
minutes (5 fois par défaut).

![Minuteries](../img/page-timers.png)

### La mesure et la reconnaissance du test

On peut choisir le test, ou laisser **AUTO** : la fiole est lue sur tous les
nuanciers étalonnés et le boîtier garde ceux auxquels sa couleur correspond.

- Un seul test possible (l'orange de l'iode) : c'est lui.
- Plusieurs tests de même teinte (un violet clair, c'est nitrite **ou**
  nitrate) : si la fiole d'un seul de ces tests attendait sur sa minuterie,
  c'est celui-là. Sinon le boîtier **demande** : il propose les tests
  possibles avec la valeur que donnerait chacun, on choisit (ou on abandonne).
- Aucun nuancier ne correspond : le plus proche est indiqué, en erreur, et
  rien n'est envoyé.

Chaque résultat a un état : `ok`, `warning` (lumière qui a dérivé mais
corrigée, couleur un peu hors nuancier, fiole non homogène...) ou `error`. Par
défaut seuls les `ok` sont envoyés.

### Trois garde-fous

- **Chambre vide.** À chaque étalonnage, le boîtier retient l'aspect de la
  plaque sans fiole. Si la mesure trouve la même chose, il répond « pas de
  fiole » au lieu d'une valeur (réglage *Chambre vide*, 0 pour l'éteindre).
- **Réaction finie ?** Avec *Relire après* (par exemple 30 s), la couleur est
  lue une seconde fois : la valeur est celle de la seconde lecture, et si la
  couleur a bougé entre les deux le résultat passe en `warning` (« la couleur
  évolue encore ») et n'est pas envoyé. Éteint par défaut : la mesure dure
  d'autant plus longtemps.
- **Contact de tiroir** (option du §3.1). Tiroir ouvert, la mesure est
  refusée. À la fermeture, si une fiole attendait sur sa minuterie, la mesure
  part toute seule (réglage *Mesure à la fermeture du tiroir* : jamais, si une
  fiole est prête, à chaque fermeture).

### La carte mémoire

Avec une carte micro-SD (option du §3.8), le boîtier garde dessus :

- les photos de **chaque étalonnage** (la carte du kit, la plaque vide) et son
  fichier : on peut comparer deux étalonnages à un an d'écart ;
- les **dernières mesures de chaque test** (20 par défaut, réglage *Carte
  mémoire*), avec leur photo et tout le détail du calcul.

On les consulte dans l'onglet *Debug* de la page, ou en lisant la carte sur un
ordinateur (`reef-colorimeter/measurements/<test>/`, `.../calibrations/<test>/`).
Sans carte, rien ne change : la mémoire interne garde ce qu'il faut pour
fonctionner, et les 10 dernières mesures tous tests confondus.

### Écran et boutons

| | 1 bouton | 2 boutons | 3 boutons | molette |
|---|---|---|---|---|
| Test suivant | appui court | A court | A court | tourner |
| Test précédent | | | A long | tourner |
| Mesurer / valider | appui long (0,7 s) | B court | B court | appui |
| Lancer / arrêter la minuterie du test affiché | double appui | B long | C | appui long |
| Retour (abandonner, retirer une fiole prête, revenir à AUTO) | 3 s | A long | B long | 3 s |

**Après un résultat**, dès que Home Assistant a répondu (une seconde ou deux,
voir [Enregistrement des valeurs et dosage assisté](#enregistrement-des-valeurs-et-dosage-assisté)),
l'écran ajoute la tendance par rapport à la valeur précédente : `ppb -10 (60)`
se lit « 10 de moins que les 60 de la dernière fois ». Quand une pompe doseuse
propose une autre dose, la ligne du bas indique `OK: dose 2.1>2.5`. **OK**
ouvre alors la question (la pompe, la dose qu'elle prendrait) ; **OK une
seconde fois l'applique**. Tout autre bouton, ou deux minutes sans réponse,
laisse la pompe comme elle est : la proposition reste en attente dans Home
Assistant. S'il n'y a rien à répondre (`dose 2.1 confirmed`,
`suspect: test again`, ou aucune pompe sur cette chimie), n'importe quel
bouton acquitte le résultat comme avant. Les textes de l'écran sont en
anglais.

![Enchaînement des écrans](../img/screen-flow.svg)

*L'enchaînement des écrans (avec la molette ; pour les boutons, voir le tableau ci-dessus).*

### Le menu

La liste des tests se termine par **MENU** ; **OK** l'ouvre. Dans le menu :

| | 1 bouton | 2 boutons | 3 boutons | molette |
|---|---|---|---|---|
| Ligne suivante / précédente | appui court | A court | A court / A long | tourner |
| Ouvrir, faire | appui long (0,7 s) | B court | B court | appui |
| Remonter d'un niveau | double appui | B long | C | appui long |
| Quitter le menu | 3 s | A long | B long | 3 s |

Il se ferme seul après une minute sans bouton.

Avec la molette, les listes s'arrêtent à la première et à la dernière ligne ;
avec des boutons, elles recommencent.

![Carte du menu](../img/menu-map.svg)

*Les pages du menu. En vert : agit et quitte le menu. En orange : agit et y reste. En gris : simple affichage. `*` : avec le paquet `sleep` ou `battery`. `< Back` remonte d'un niveau.*

![Pages du menu](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, puis les tests (groupés par marque au-delà de 5)
├─ Timers         en cours (OK = annuler), Start... pour en lancer une
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  âge de l'étalonnage, ! au-delà d'un an
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       version, Restart
└─ Power off      veille profonde, après confirmation (sleep / battery)
```

*My tests* retire un test des boutons et du menu sans toucher à son
étalonnage ; la page le règle aussi (*Réglages*, colonne *Sur le boîtier*).
*Results > Send waiting* envoie tout de suite les valeurs qui attendent Home
Assistant, *Dose to confirm* rouvre la question de la pompe. L'étalonnage
demande de placer les pastilles sur une photo : le menu indique seulement
l'adresse de la page. *Sleep after* et *Power off* n'apparaissent qu'avec le
paquet `sleep` ou `battery`. Les textes de l'écran sont en anglais.

### LED d'état

Éteinte : rien à faire. Bleu : mesure en cours. Jaune clignotant : une fiole
est prête. Violet clignotant : une question, quel test ? ou appliquer cette
dose ? Vert, orange, rouge : résultat `ok`, `warning`, `error`.

## 7. Home Assistant

**Entités** : dernière valeur, dernier résultat, état, minuteries, valeurs en
attente, bouton *Mesurer*, caméra de la chambre, éclairage (plus LED, batterie,
voix, mise à jour selon les options).

Avec le paquet `sleep` ou `battery`, le bouton *Power off* met le boîtier en
veille tout de suite, sans confirmation : les minuteries en cours sont perdues.
Il est sans effet pendant une mesure. En veille, le boîtier n'est plus sur le
réseau : seul le bouton A (le poussoir de la molette) le réveille, pas Home
Assistant.

Deux réglages du paquet `sleep` y sont aussi : *Automatic sleep* (coupé : le
boîtier ne s'endort que si on le demande) et *Sleep after*, de 1 à 120 minutes
sans activité. Ils suivent le menu et la page.

Le capteur *Status* passe à `sleeping` juste avant la veille et garde cette
valeur jusqu'au réveil ; un boîtier qui disparaît sans s'endormir (courant
coupé) devient *indisponible*.

**Actions** (`esphome.<nom>_...`, le nom du boîtier avec des `_`) :
`measure` (test : un identifiant, `auto`, ou vide pour le test sélectionné),
`timer_start` (test, seconds : 0 = le temps du test), `timer_cancel`,
`choose`, `discard`, `send_waiting`, `power_off`, `dose_answer` (advice : l'identifiant
d'une dose proposée tel que le donne `get_state` ; apply : true pour la régler
sur la pompe, false pour la laisser en attente), `get_state`.

**Événements** : `esphome.reef_colorimeter_measurement` (test, parameter,
value, unit, status, time) et `esphome.reef_colorimeter_timer` (event :
started / finished / reminder, test, label, name).

### La carte Lovelace

![Carte](../img/card-timers.png)

Ce bouton ouvre la carte dans le **Marketplace** de votre Home Assistant ; cliquez
ensuite sur *Installer*, puis rechargez la page :

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Avant Home Assistant 2026.11, le même bouton ouvre HACS. La carte est un dépôt
personnalisé : il faut un compte GitHub relié au Marketplace.

Sinon, à la main :

1. Copiez `dist/reef-colorimeter-card.js` dans `config/www/`.
2. *Paramètres > Tableaux de bord > Ressources* : ajoutez
   `/local/reef-colorimeter-card.js` (module JavaScript).

Ajoutez ensuite la carte *Reef colorimeter* au tableau de bord.

La carte trouve toute seule les colorimètres de Home Assistant : leur nom, leur
page et leur capteur d'état. S'il y en a plusieurs, elle affiche une liste ;
pour la fixer sur l'un d'eux, choisissez-le dans l'éditeur de la carte, ou en
YAML :

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # facultatif
```

Elle montre les minuteries, lance la mesure, pose la question quand deux tests
ont la même couleur et affiche le dernier résultat, avec sa tendance et la
dose qu'une pompe en déduit (*Appliquer* / *Pas maintenant*, voir plus bas).

Le bouton ⏻, en haut, met le boîtier en veille après confirmation (paquet
`sleep` ou `battery`).

**Poste et étalonnage depuis la carte.** Le bouton ◎ (ou *Configurer*,
*Étalonner* tant qu'il manque quelque chose) ouvre ces deux écrans de la page
dans une fenêtre. Ils passent par Home Assistant : cela marche en HTTPS et à
distance, sans demander le mot de passe de la page.

![La dose proposée, sur la carte](../img/card-dose.png)

### Enregistrement des valeurs et dosage assisté

Chaque valeur est enregistrée par l'action `reeftank.water_test` (aquarium,
paramètre, valeur, date de la mesure) : indiquez le nom de l'aquarium dans le
YAML (`aquarium:`) ou dans *Réglages*. Le capteur de chimie de reeftank est
l'endroit où les autres intégrations lisent le dernier test.

**La réponse revient sur le boîtier.** Dans le même appel, reeftank dit
comment la valeur se situe par rapport à la précédente, et demande aux pompes
doseuses de cet aquarium ce qu'elles en font : une tête de ReefDose
(intégration redsea) ou un canal de Reefdoser EVO (intégration aquamedic), ou une tête Chihiros (intégration reeftank), en
**dosage assisté** sur cette chimie recalcule sa dose avec la nouvelle valeur.
L'écran, la page et la carte Lovelace affichent alors :

- la **tendance** : de combien la valeur a bougé, en hausse ou en baisse, et
  depuis quelle valeur (avec sa date sur la page) ;
- pour chaque pompe, sa **dose actuelle et celle qu'elle propose** (par
  exemple 2,1 → 2,5 mL par jour), avec une mention quand la variation a été
  plafonnée par la limite de la pompe (20 % par défaut) ;
- ou **dose confirmée** quand la dose actuelle est la bonne, ou **test à
  refaire** quand la valeur ne colle pas avec ce que prévoit l'historique de
  la pompe : aucune dose n'est proposée sur une valeur douteuse.

![La dose proposée, sur la page](../img/page-dose.png)

**Oui ou non.** Rien n'est changé sur une pompe sans votre réponse :

- **oui** (*Appliquer* sur la page ou la carte, OK deux fois sur le boîtier) :
  la dose est réglée sur la pompe par `reeftank.dose_apply`, et le boîtier dit
  si la pompe l'a prise ;
- **non** (*Pas maintenant*, tout autre bouton, ou pas de réponse) : rien
  n'est envoyé. La proposition reste en attente dans Home Assistant, où le
  bouton *Appliquer la dose proposée* de la pompe fonctionne toujours, et
  *Appliquer quand même* reste sur la page et la carte jusqu'à la prochaine
  mesure de cette chimie.

Une proposition qui n'est plus d'actualité (un test plus récent enregistré
entre-temps, une autre dose réglée sur la pompe) est refusée au moment où vous
l'acceptez : rien n'est appliqué et le boîtier le dit. Refaites une mesure, ou
regardez la pompe dans Home Assistant.

Ce qu'il faut : les intégrations reeftank, redsea et aquamedic dans une
version qui a le conseil de dose (`reeftank.dose_advice` dans *Outils de
développement > Actions*) ; la pompe placée dans l'aquarium reeftank, en
*dosage assisté* sur la chimie, avec sa puissance et le volume d'eau connus ;
et, comme pour l'enregistrement des valeurs, le boîtier autorisé à exécuter
des actions Home Assistant (une option du boîtier dans l'intégration ESPHome).
Avec un reeftank plus ancien, la valeur est toujours enregistrée, sans
tendance venue de Home Assistant ni dose.

Sans Home Assistant, le boîtier compare avec la dernière valeur qu'il a
gardée lui-même pour ce paramètre (la page le précise) ; les valeurs attendent
et partent à la reconnexion, et la dose est alors demandée pour la dernière.

Dans le YAML, le déclencheur `on_dose` du composant dit ce qu'une pompe a
répondu et ce qu'est devenue une proposition (un bip, une phrase : voir
`esphome/README.md`).

Pour une autre destination, une automatisation sur l'événement suffit :

```yaml
trigger:
  - platform: event
    event_type: esphome.reef_colorimeter_measurement
    event_data: { parameter: no3, status: ok }
action:
  - service: redsea.record_measurement      # voir ses champs dans Outils de développement
    data:
      device_id: <tête de ReefDose>
      parameter: no3
      value: "{{ trigger.event.data.value | float }}"
```

### Faire parler le boîtier

Avec le paquet `speaker`, le boîtier est un lecteur multimédia de Home
Assistant. Le blueprint `homeassistant/reef_colorimeter_voice.yaml` dit la
phrase de votre choix (« Iode prêt pour la mesure ») à la fin de chaque
minuterie, avec n'importe quelle synthèse vocale et sur n'importe quelle
enceinte : celle du boîtier, ou une enceinte de la pièce si vous n'avez qu'un
buzzer.

Sans Home Assistant, les paquets `voice-fr` et `voice-en` font la même chose
avec des phrases enregistrées dans le firmware (« Nitrate, prêt pour la
mesure »), une par paramètre courant. La voix est celle d'un synthétiseur
libre, assez mécanique : `tools/make_voice.py` les régénère, et vous pouvez
remplacer les fichiers de `esphome/voice/` par les vôtres.

### MQTT

Le paquet `mqtt` publie aussi les résultats (`<nom>/measurement`) et les
minuteries (`<nom>/timer`) sur un broker.

## 8. Limites connues

- Jamais essayé sur du matériel : l'ordre des couleurs du décodeur JPEG
  (option *Inverser rouge et bleu* dans Réglages si les couleurs lues sont
  fausses), la tenue de l'exposition figée, les délais des boutons, le son et
  l'ampli I2S sont à valider. Le paquet `speaker` et les options de la
  configuration `test-all-options` n'ont été que validés par ESPHome, pas
  compilés.
- Les zones des nuanciers du catalogue et les temps de réaction (iode 20 min,
  nitrate 9 min) sont marqués « non vérifiés » ; le nitrite n'a pas de temps
  dans le catalogue : indiquez le vôtre.
- Le seuil « chambre vide », la carte mémoire, le contact de tiroir et la voix
  enregistrée n'ont, eux non plus, jamais vu de matériel.
- Les logements de l'ILS, de l'aimant et de la carte du chargeur sont dessinés
  d'après les cotes courantes de ces pièces, sans les avoir en main : mesurez
  les vôtres avant d'imprimer.
- Le support de carte suit les cotes relevées sur une carte Freenove ; celles
  de la caméra (hauteur de sa base carrée, diamètre de sa partie ronde) ont été
  lues sur des photos. Il n'a pas encore été imprimé : attendez-vous à le
  retoucher après un premier essai.
- Tendance et dose proposée : vérifiées avec le vrai code des trois
  intégrations dans un Home Assistant de test (une valeur enregistrée, la tête
  de ReefDose et le canal de Reefdoser qui répondent, la dose réglée sur une
  pompe simulée) et avec le boîtier simulé pour la page et la carte ; le côté
  firmware compile mais n'a jamais parlé à un vrai Home Assistant, et aucune
  dose n'a jamais été réglée ainsi sur une vraie pompe. Vérifiez les premières
  sur la pompe.
- La page n'a pas de mot de passe par défaut (`username` / `password` dans
  `reef_colorimeter:` pour en mettre un). Qui peut l'ouvrir peut accepter une
  dose proposée.

## 9. Pour développer

```
make -C test/host                    # calculs, minuteries, boutons, chambre simulée
python3 tools/mock_device.py         # faux boîtier : la page sur http://127.0.0.1:8765
python3 test/page/test_page.py       # la page dans un navigateur (Playwright)
python3 test/page/test_card.py       # la carte Lovelace, idem
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # la vidéo de montage et d'utilisation (avec Home Assistant et le dosage assisté), un fichier par langue (après freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
