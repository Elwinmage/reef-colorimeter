# Kolorymetr rafowy 🧪
> Część [**ekosystemu ReefTech**](https://elwinmage.github.io/reeftank/)
>
> <a href="https://elwinmage.github.io/elwintech/pl/"><img src="https://raw.githubusercontent.com/Elwinmage/elwintech/main/assets/icones/ha-house-view-component.webp" height="24" align="absmiddle" alt="ElwinTech" /></a> ReefTech to akwarystyczna część [**ElwinTech**](https://elwinmage.github.io/elwintech/pl/) — cały dom w Home Assistant, z animowanym widokiem 3D.
<p align="center">
  <img src="../../icon.png"  width="50%"/>
</p>

[![GH-release](https://img.shields.io/github/v/release/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/releases)
[![CI](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml/badge.svg)](https://github.com/Elwinmage/reef-colorimeter/actions/workflows/ci.yml)
[![GH-last-commit](https://img.shields.io/github/last-commit/Elwinmage/reef-colorimeter.svg?style=flat-square)](https://github.com/Elwinmage/reef-colorimeter/commits/main)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](https://opensource.org/licenses/MIT)
[![BuyMeCoffee](https://img.shields.io/badge/buy%20me%20a%20coffee-donate-yellow.svg?style=flat-square)](https://paypal.me/Elwinmage)

# Dostępne języki: [<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/README.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/fr/README.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/de/README.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/es/README.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/it/README.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/nl/README.nl.md) <img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="5%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="5%"/>](https://github.com/Elwinmage/reef-colorimeter/blob/main/doc/pt/README.pt.md)

Odczytuje zamiast oka kolorymetryczne testy wody akwarium rafowego (azotany,
azotyny, jod…): komora wydrukowana w 3D, płytka ESP32-S3 z kamerą, firmware
ESPHome i karta Home Assistant.

## 🎬 Wideo

![Montaż i użytkowanie kolorymetru, 2 minuty](../img/video-en.webp)

Dwie minuty: komora składana część po części, płytki kalibracyjne, trzy
fiolki odczytane jedna po drugiej, a potem wyniki wysyłane przez Wi-Fi do
Home Assistant i dwie pompy dozujące, które przyjmują proponowaną dawkę.
Napisy po angielsku, także [po francusku](../img/video-fr.webp).

## Funkcje

![Komora w przekroju](../img/sections_default.png)

- Fiolka stoi w zamkniętej komorze, zawsze w tym samym świetle. Skalę barw
  każdego testu fotografuje się raz; szare pola widoczne na każdym zdjęciu
  korygują dryf światła.
- **Liczniki czasu reakcji**, kilka naraz: pierwsza gotowa fiolka jest
  odczytywana jako pierwsza, urządzenie piszczy (lub mówi) i ją wybiera.
- **Rozpoznaje test** po kolorze fiolki; gdy dwa testy mają ten sam odcień
  (azotyny i azotany), rozróżniają je liczniki czasu albo urządzenie pyta.
- Trzy zabezpieczenia: pusta komora daje „brak fiolki" zamiast wartości,
  opcjonalny drugi odczyt wykrywa niezakończoną reakcję, a czujnik szuflady
  odrzuca pomiar przy otwartej szufladzie (i uruchamia go, gdy szuflada
  zamyka się na gotowej fiolce).
- Z **kartą pamięci** zachowywane są zdjęcia każdej kalibracji i ostatnie
  pomiary każdego testu, wraz ze zdjęciem.
- Działa **samodzielnie** (ekran i przyciski), **przenośnie** (własne Wi-Fi i
  własna strona, bez Home Assistant) oraz z **Home Assistant** (encje, akcje,
  karta): ten sam firmware, wszystko naraz. Wartości są zapisywane w integracji
  [reeftank](https://github.com/Elwinmage/ha-reeftank-component); gdy Home
  Assistant jest niedostępny, czekają w urządzeniu.
- **Trend i dawka.** Zapisana wartość wraca z informacją, jak zmieniła się od
  poprzedniej, oraz z dawką, którą każda pompa dozująca w dozowaniu
  wspomaganym z niej wylicza
  ([redsea](https://github.com/Elwinmage/ha-reefbeat-component) ReefDose,
  [aquamedic](https://github.com/Elwinmage/ha-aquamedic-component) Reefdoser
  EVO, reeftank Chihiros): „jod 50 ppb, o 10 mniej; dawka 2,1 → 2,5 mL dziennie". Tak ustawia ją
  na pompie, nie zostawia ją do decyzji: na ekranie, na stronie i na karcie.

> **Stan: 0.4.0, jeszcze niewypróbowany na prawdziwym sprzęcie.** Firmware
> kompiluje się dla obu płytek, a jego logika jest testowana na komputerze z
> symulowaną komorą; żadna część nie została jeszcze wydrukowana. Ograniczenia
> opisuje instrukcja.

## Płytka główna

![Płytka główna](../img/main-board-3d.webp)

[**Lista elementów**](parts.pl.md): wszystko, co trzeba kupić do tej płytki, według rodzajów, z nadrukowanymi oznaczeniami.

[**Widok 3D do obracania**](../3d/main-board.html): pobierz tę stronę i otwórz ją w przeglądarce; działa bez sieci (widok z góry i z dołu, rozłożony, w obudowie).

Wszystko na jednej płytce: płytkę kamery wpina się od spodu, a ekran, pokrętło, ładowarka i przetwornica są na wierzchu. Pliki Gerber, lista elementów i części do druku są w [`pcb/`](../../pcb/README.md) i `cad/exports/power-board/`. Żadna płytka nie została jeszcze wykonana.

| | |
|---|---|
| ![case](../img/power-board-case.png) | ![below](../img/power-board-3d-below.png) |

## Instrukcja

**[Instrukcja](guide.pl.md)**: minimalny zestaw (komora, płytka z kamerą i
oświetlenie), potem każda opcja osobno: czujnik szuflady, ekran, przyciski,
akumulator, dźwięk, dioda stanu, karta pamięci; firmware, pierwsza
konfiguracja, codzienne użytkowanie i Home Assistant.

| | |
|---|---|
| ![Strona urządzenia](../img/page-choose.png) | ![Mały ekran](../img/screen-096.png) ![Karta Lovelace](../img/card-timers.png) ![Górny pokład](../img/top-deck-exploded.png) |

<!-- ecosystem:start -->

## Powiązane projekty

Projekty ReefTech uzupełniają się: integracje wprowadzają sprzęt do Home Assistant, karta go wyświetla i steruje nim, a zasilanie awaryjne utrzymuje go w ruchu podczas przerwy w zasilaniu. Każdy działa również samodzielnie.

<p align="center"><a href="https://elwinmage.github.io/reeftank/"><img src="https://raw.githubusercontent.com/Elwinmage/reeftank/main/assets/flower/ecosystem-flower.png" width="480" alt="ReefTech project ecosystem" /></a></p>

<table>
  <tr>
    <th width="100px"></th>
    <th>Projekt</th>
    <th>Rola</th>
    <th>Współpracuje z</th>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/main/icon.png" width="64" alt="ha-reefbeat-component" /></td>
    <td>🐠<br /><a href="https://github.com/Elwinmage/ha-reefbeat-component"><b>ha-reefbeat-component</b></a></td>
    <td>Urządzenia Red Sea ReefBeat, sterowane lokalnie bez chmury: ReefATO+, ReefControl, ReefControl-Power, ReefDose, ReefLed, ReefMat, ReefRun i ReefWave.<br />blueprint alertów dla nietypowych trybów, kalibracji i niskiego poziomu baterii. <a href="https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https://raw.githubusercontent.com/Elwinmage/ha-reefbeat-component/refs/heads/main/blueprints/automation/redsea_alerts.en.yaml"><img src="https://my.home-assistant.io/badges/blueprint_import.svg" alt="Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled." /></a></td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-aquamedic-component/main/icon.png" width="64" alt="ha-aquamedic-component" /></td>
    <td>🌊<br /><a href="https://github.com/Elwinmage/ha-aquamedic-component"><b>ha-aquamedic-component</b></a></td>
    <td>Pompy Aqua Medic przez chmurowe API Gizwits: pompy cyrkulacyjne EcoDrift i SmartDrift, pompy DC Runner obiegowe i do odpieniacza, pompy dozujące Reefdoser EVO 1, EVO 3 i EVO 5.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-vson-component/main/icon.png" width="64" alt="ha-vson-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-vson-component"><b>ha-vson-component</b></a></td>
    <td>Automatyczne karmniki VSON przez chmurowe API VSON: karmnik WP8621 (karmienie, bateria, alert niskiego poziomu karmy) i generyczne wykrywanie dowolnego innego urządzenia VSON. WP8621 może też działać w pełni lokalnie na ESPHome.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-maintenance-component/main/icon.png" width="64" alt="ha-reef-maintenance-component" /></td>
    <td>🐙<br /><a href="https://github.com/Elwinmage/ha-reef-maintenance-component"><b>ha-reef-maintenance-component</b></a></td>
    <td>Śledzenie czyszczenia i zużycia sprzętu, do którego Home Assistant nie ma dostępu: pompy cyrkulacyjne, pompy obiegowe, odpieniacze, reaktory, wszystko co obsługujesz ręcznie.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-card/main/icon.png" width="64" alt="ha-reef-card" /></td>
    <td>🪸<br /><a href="https://github.com/Elwinmage/ha-reef-card"><b>ha-reef-card</b></a></td>
    <td>Interaktywny widok graficzny każdego urządzenia na pulpicie i jedyny sposób edycji zaawansowanych harmonogramów. Odczytuje trzy integracje przez wspólny kontrakt <code>reef_role</code>, bez konfiguracji po stronie karty. Rysuje też przepływy energii z reefbeatEnergyBackup. Jej karta akwarium ożywia Twój zbiornik dzięki ha-reeftank-component.</td>
    <td>wszystkie cztery integracje oraz ha-reeftank-component dla akwarium</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reeftank-component/main/icon.png" width="64" alt="ha-reeftank-component" /></td>
    <td>🐟<br /><a href="https://github.com/Elwinmage/ha-reeftank-component"><b>ha-reeftank-component</b></a></td>
    <td>Żywy obraz Twojego zbiornika na pulpicie: Twoje zdjęcie, oświetlone prawdziwymi lampami, z animowanymi rybami i koralowcami oraz Twoimi urządzeniami i encjami. Przechowuje akwaria i ich obsadę, rejestruje karmienia.</td>
    <td>ha-reef-card</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reeftank-catalog/main/icon.png" width="64" alt="reeftank-catalog" /></td>
    <td>🐡<br /><a href="https://github.com/Elwinmage/reeftank-catalog"><b>reeftank-catalog</b></a></td>
    <td>Ryby, koralowce i tekstury karty akwarium, pobierane i aktualizowane przez ha-reeftank-component.</td>
    <td>ha-reeftank-component</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/icon.png" width="64" alt="reef-colorimeter" /></td>
    <td>🧪<br /><b>reef-colorimeter</b><br /><i>(to repozytorium)</i></td>
    <td>🚧 <b>W trakcie tworzenia.</b> Komora wydrukowana w 3D i kamera ESP32-S3, które zamiast oka odczytują kolorymetryczne testy wody (azotany, azotyny, jod…), samodzielnie lub z Home Assistant. Wartości zapisywane w ha-reeftank-component, z trendem i dawką, którą proponuje z nich ReefDose, Reefdoser EVO lub pompa Chihiros w dozowaniu wspomaganym, stosowaną po twoim „tak”.</td>
    <td>ha-reeftank-component, oraz ha-reefbeat-component lub ha-aquamedic-component do dozowania wspomaganego (Red Sea, Aqua Medic)</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reef-co2-scrubber/main/icon.png" width="64" alt="reef-co2-scrubber" /></td>
    <td>🫧<br /><a href="https://github.com/Elwinmage/reef-co2-scrubber"><b>reef-co2-scrubber</b></a></td>
    <td>🚧 <b>W trakcie tworzenia.</b> Wydrukowany w 3D pochłaniacz CO₂ z recyrkulacją (wapno sodowane): powietrze z kubka odpieniacza wraca przez wapno sodowane, zamiast trafiać do pokoju. Z łapaczem wody i nadzorem w Home Assistant: zużycie wapna sodowanego widziane przez kamerę, przepływ powietrza i poziom łapacza, własna karta Lovelace i blueprint trzech alertów.</td>
    <td>samodzielnie: karta Lovelace i blueprint są w zestawie</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/ha-reef-blueprints/main/icon.png" width="64" alt="ha-reef-blueprints" /></td>
    <td>🐬<br /><a href="https://github.com/Elwinmage/ha-reef-blueprints"><b>ha-reef-blueprints</b></a></td>
    <td>Blueprinty automatyzacji wspólne dla całego ekosystemu: zaległe konserwacje znajdowane przez kontrakt <code>reef_role</code>, urządzenia, które przestały odpowiadać, okresowy test grzałek i nadzór przekaźników. Osiem języków.</td>
    <td>wszystkie cztery integracje</td>
  </tr>
  <tr>
    <td><img src="https://raw.githubusercontent.com/Elwinmage/reefbeatEnergyBackup/main/icon.png" width="64" alt="reefbeatEnergyBackup" /></td>
    <td>⚡<br /><a href="https://github.com/Elwinmage/reefbeatEnergyBackup"><b>reefbeatEnergyBackup</b></a></td>
    <td>Zasilanie awaryjne na wypadek przerw w zasilaniu. Pakiet 24V LiFePO₄ sterowany przez Raspberry Pi, ze stopniowym obniżaniem prędkości pomp zależnie od stanu naładowania.</td>
    <td>samodzielnie lub razem z ha-reefbeat-component i ha-reef-card</td>
  </tr>
</table>

Wszystkie są udokumentowane razem na [stronie projektu ReefTech](https://elwinmage.github.io/reeftank/).

<!-- ecosystem:end -->

## Zawartość repozytorium

```
cad/           części do druku: model FreeCAD, generator, walidacja, STL/STEP   (cad/README.md)
esphome/       firmware
  components/reef_colorimeter/   komponent ESPHome (C++), jego strona (index.html)
  packages/    jeden YAML na płytkę i na opcję: ekran, przyciski, brzęczyk, głośnik, głos, LED,
               akumulator, karta pamięci, czujnik szuflady, MQTT, światło przez MOSFET lub przekaźnik
  voice/       zdania mówione pakietów głosowych
  builds/      gotowe obrazy wydań
  reef-colorimeter.yaml          konfiguracja do skopiowania i dostosowania
dist/          karta Home Assistant
pcb/           płytka główna (płytka kamery, ekran, pokrętło, ładowarka, 5 V, odcinanie zasilania, światło, brzęczyk): projekt KiCad, pliki Gerber, lista elementów (pcb/README.md)
homeassistant/ blueprint: ogłoś, która fiolka jest gotowa
doc/           instrukcja w ośmiu językach (doc/<język>/), jej obrazy i wideo (doc/img)
test/          testy na komputerze (symulowana komora) i testy strony oraz karty w przeglądarce
tools/         symulowane urządzenie do rozwoju, kopia katalogu, obrazy dokumentacji,
               zdania mówione (make_voice.py), wideo (video/)
```

Testy, które potrafi odczytać, pochodzą z
[reeftech-catalog](https://github.com/Elwinmage/reeftech-catalog) (testy wody
ze skalą barw); kopia jest wbudowana, a urządzenie odświeża ją raz dziennie,
gdy ma sieć.

## Licencja

MIT, zobacz [LICENSE](../../LICENSE). Czcionki DejaVu w `cad/fonts` i
`esphome/fonts` mają własną licencję (`DejaVu-LICENSE.txt`).
