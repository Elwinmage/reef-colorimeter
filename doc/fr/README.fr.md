# reef-colorimeter-firmware

[<img src="https://flagcdn.com/48x36/gb.png" width="24" height="18" alt="English" />](../../README.md)
[<img src="https://flagcdn.com/48x36/fr.png" width="24" height="18" alt="Français" />](README.fr.md)

Firmware ESP32-S3 qui lit les tests colorimétriques d'aquarium (nitrate,
nitrite, iode…) dans une chambre fermée, caméra et lumière fixes, et enregistre
la valeur dans Home Assistant via l'intégration
[reeftank](https://github.com/Elwinmage/ha-reeftank-component). La chambre
imprimée en 3D a son propre dépôt (reef-colorimeter-chamber).

> État : première version, **pas encore essayée sur la vraie chambre**. Le cœur
> d'analyse est testé sur PC (`make -C test/host`), le firmware compile pour les
> deux cartes, la page web a été parcourue sur une maquette de l'API.

## Fonctionnement

1. **Poste** (une fois) : plaque fiole en place, on indique la position de la
   fiole, une zone blanche (pour l'exposition) et les **pastilles de référence**
   collées dans les coins de la plaque. La caméra passe ensuite en manuel
   complet (exposition, gain et balance des blancs fixes).
2. **Étalonnage** (une fois par test, puis environ une fois par an) : la carte
   du test est photographiée sur sa plaque d'étalonnage. La liste des tests vient
   de [reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (entrées
   `water_tests` avec une carte de couleurs) : le catalogue connaît la position
   des pastilles, il suffit de caler un cadre sur les coins de la carte. On
   remet la plaque fiole : les couleurs de ses pastilles de référence sont
   mémorisées avec l'étalonnage.
3. **Mesure** : fiole en place, bouton (ou page web, ou Home Assistant). Les
   pastilles vues maintenant sont comparées à celles de l'étalonnage : la dérive
   de lumière / caméra est calculée et retirée de la couleur de la fiole, lue
   ensuite sur les pastilles de la carte (CIELAB, CIEDE2000). Le test peut être
   reconnu à sa couleur (« automatique »).
4. La valeur part vers `reeftank.water_test` si la mesure est propre ; chaque
   mesure garde sa photo et la trace JSON de la décision (onglet Debug).

Facultatif : des **points fiole** (fiole de valeur connue) remplacent l'échelle
de la carte à partir de deux points.

Red Sea NO2 et NO3 ont la même teinte : la reconnaissance automatique ne peut pas
les séparer, il faut choisir le test.

## Installation

```
pio run -e freenove_s3_cam -t upload
```

Premier démarrage : réseau Wi-Fi `ReefColorimeter-XXXX`, mot de passe
`reefcolorimeter`, puis http://192.168.4.1 et onglet **Réglages**. Un appui de
5 s sur le bouton rouvre ce portail. Ensuite : `http://reef-colorimeter.local`.

Dans **Réglages > Home Assistant** : URL, jeton d'accès longue durée et
aquarium reeftank.

## Mises à jour

Téléversement d'un `.bin` depuis la page, ou automatique depuis la dernière
release GitHub (`manifest.json`, contrôle SHA-256, versions de développement
exclues). Le workflow **Release** construit les deux cartes et publie les images.

Voir le [README anglais](../../README.md) pour le câblage, l'API et les limites.
