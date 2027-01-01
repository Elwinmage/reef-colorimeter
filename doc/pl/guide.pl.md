[← Powrót do strony głównej](README.pl.md)

[<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/>](../en/guide.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/>](../fr/guide.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/>](../de/guide.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/>](../es/guide.es.md) [<img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/>](../it/guide.it.md) [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/>](../nl/guide.nl.md) <img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>](../pt/guide.pt.md)

# Kolorymetr rafowy: montaż, konfiguracja i użytkowanie

> Przetłumaczono z [instrukcji angielskiej](../en/guide.md); w razie różnic
> obowiązuje ona.

Kolorymetr odczytuje kolorymetryczne testy wody (azotany, azotyny, jod…)
zamiast oka: fiolka stoi w zamkniętej komorze, zawsze w tym samym świetle,
kamera ją fotografuje i porównuje jej kolor ze skalą barw zestawu,
sfotografowaną raz.

> **Stan.** Firmware kompiluje się dla obu płytek, a jego logika jest
> testowana na komputerze z symulowaną komorą, ale **nic jeszcze nie działało
> na prawdziwej płytce** i żadna część nie została wydrukowana. Zobacz *Znane
> ograniczenia*.

![Montaż i użytkowanie kolorymetru, 2 minuty](../img/video-en.webp)

**Wideo (2 min, napisy angielskie):** komora składana część po części, trzy
fiolki odczytane, potem Home Assistant i dozowanie wspomagane. Także
[z napisami francuskimi](../img/video-fr.webp).

## 1. Trzy sposoby użycia

Ten sam firmware robi wszystkie trzy naraz:

| | Czego potrzeba | Jak |
|---|---|---|
| **Samodzielnie** | ekran i od 1 do 3 przycisków | wybrać test, uruchomić liczniki czasu i mierzyć przyciskami, odczytać wartość na ekranie |
| **Przenośnie** | telefon | urządzenie otwiera własne Wi-Fi i udostępnia swoją stronę: wszystko z przeglądarki, bez Home Assistant, bez sieci |
| **Home Assistant** | integracja ESPHome | encje, akcje, karta Lovelace; wartości zapisywane w reeftank |

We wszystkich trzech przypadkach wartości trafiają do Home Assistant, gdy
tylko jest osiągalny; w przeciwnym razie czekają w urządzeniu (do 50) i
wychodzą, gdy wróci, wraz z datą. Bez sieci urządzenie nie ma zegara: strona
podaje mu godzinę telefonu przy otwarciu, a wcześniejsze wartości są datowane
według ich wieku, dopóki urządzenie się nie zrestartuje.

## 2. Zestaw minimalny

Co jest potrzebne do pomiaru, i nic więcej: wydrukowana komora, płytka z
kamerą i oświetlenie. Bez ekranu i przycisków wszystko robi się ze strony
urządzenia (telefon lub komputer) albo z Home Assistant. Cała reszta to opcje,
do dodania w dowolnej chwili (§3). Oznaczenia wszystkich części zebrano w
§3.10.

| | Czego potrzeba |
|---|---|
| Płytka | **Freenove ESP32-S3-WROOM CAM** lub **Seeed XIAO ESP32S3 Sense**, zasilana kablem USB |
| Światło | 20 cm **białej taśmy LED COB 5 V**, CRI 90 lub więcej, 4000 do 5000 K, szerokość 8 mm, do pocięcia na cztery kawałki po 5 cm; MOSFET logiczny do jej przełączania (IRLZ44N lub moduł podwójny AOD4184); dwa rezystory, 220 Ω i 10 kΩ |
| Części drukowane | kaptur `01`, szuflada `02`, płytka fiolki `03`, płytka kalibracyjna dla każdej marki zestawów (`04` Red Sea, `05` Colombo), dyfuzor `06`, kapelusz `07`, uchwyt płytki `08` i jego docisk `12` |
| Drobiazgi | dwa kwadraty 20 mm z matowej szarej tektury (wzorce płytki fiolki), klej, dwa wkręty samogwintujące M3 x 8 (docisk), dwa kawałki filamentu 1,75 mm (kołki ustalające uchwytu) |

**Montaż.** Kaptur stoi na stole, na nim dyfuzor, na górze kapelusz, ze
światłem przyklejonym wewnątrz jego ramy. Płytka trafia do uchwytu,
przyklejonego na pokrywie (poniżej). Szuflada wsuwa się od przodu z białą
płytką. Druk, szczegóły i wymiary do dopasowania:
[`cad/README.md`](../../cad/README.md).

**Uchwyt płytki** (części `08` i `12`, dla płytki Freenove).

![Uchwyt płytki](../img/board-holder.png)

*Po lewej uchwyt na pokrywie; po prawej płytka na miejscu. 1 haczyki anteny,
2 gniazdo i podstawa kamery, 3 powierzchnie, na których opierają się ekran
modułu i gniazda USB, 4 przednie ograniczniki, 5 tylne ograniczniki,
6 słupki docisku, 7 kołki ustalające, 8 docisk.*

![Uchwyt płytki, przekrój wzdłuż płytki](../img/board-holder-section.png)

*Przekrój wzdłuż płytki, antena po lewej. 1 haczyk, 2 kamera na swojej
podstawie, 3 obiektyw w otworze pokrywy, 4 ekran modułu na swojej
powierzchni, 5 gniazdo USB na swojej powierzchni, 6 warga docisku na tylnej
stronie płytki, 7 kołek ustalający. Duży zielony prostokąt z tyłu to rząd
pinów.*

Płytka leży **kamerą w dół, pinami do góry**, gniazdami USB do tyłu. Ekran
modułu i dwa gniazda USB opierają się na dwóch powierzchniach uchwytu; luty
pinów niczego nie dotykają. Kamera, luźna na końcu taśmy, schodzi do gniazda,
którego dno jest jej podstawą: to gniazdo, a nie płytka, ustawia obiektyw w
osi.

1. **Przykleić uchwyt.** Jego obrys jest wygrawerowany w pokrywie, a dwa
   ślepe otwory 2 mm pokrywają się tam z otworami uchwytu: włożyć w nie dwa
   kawałki filamentu 1,75 mm o długości 6 mm, utrzymają uchwyt na miejscu,
   gdy klej wiąże. Gniazdo kamery wypada nad otworem pokrywy.
2. **Trzymać płytkę ukośnie**, koniec z USB uniesiony o około 30 stopni, i
   przesuwać ją wzdłuż, aż antena znajdzie się pod dwoma haczykami.
3. **Opuścić płytkę.** Kamera wchodzi do gniazda od strony gniazd USB (gniazdo
   jest w tym celu o 1,8 mm dłuższe z tej strony), a płytka ląduje między
   czterema ogranicznikami. Jeśli kamera, wisząc na taśmie, nie wchodzi sama,
   poprowadzić ją od boku uchwytu, który jest otwarty. Karta pamięci może
   zostać w swoim gnieździe.
4. **Przykręcić docisk** na jego dwóch słupkach, warga na tylnej stronie
   płytki, między dwoma rzędami pinów: dwa wkręty M3 x 8, delikatnie. Warga
   dotyka płytki, zanim nóżki dotkną słupków: to wkręty trzymają płytkę.

Aby wyjąć płytkę: dwa wkręty, docisk, potem unieść koniec z USB; przewody
mogą zostać podłączone. Gniazda USB pozostają wolne pod dociskiem, a wycięcie
pokładu pozwala kablowi dotrzeć do każdego z nich.

Przyciski BOOT i RST płytki oraz jej diody lądują pod spodem, poza zasięgiem.
Zaprogramować płytkę przed montażem albo przez gniazdo oznaczone `USB-UART` z
tyłu płytki (czytelne, gdy płytka jest na miejscu), które powinno samo
przełączyć ją w tryb programowania; późniejsze aktualizacje idą przez Wi-Fi.

> **Dwa wymiary do sprawdzenia przed drukiem.** Wysokość kwadratowej podstawy
> kamery (`cam_sq_h`, 2,5 mm, oszacowana ze zdjęcia): podstawa w uchwycie jest
> 0,3 mm niżej; przy wyższej podstawie płytka opierałaby się na kamerze, przy
> niższej kamera miałaby luz. I wysokość ekranu modułu oraz gniazd USB nad
> płytką (`comp_h`, 3,2 mm): położyć płytkę płasko na stole, kamera z boku,
> oba muszą go dotykać jednocześnie.

Pozostawiona luzem kamera jest trzymana przez swoje gniazdo z trzech stron i
przez ekran modułu od góry; w stronę gniazd USB zostaje jej 1,8 mm. Kawałek
cienkiej dwustronnej taśmy między nią a ekranem usuwa ten luz: przykleić go
przy pierwszym montażu, z kamerą w gnieździe, aby związał w odpowiednim
miejscu.

Dla XIAO nie ma jeszcze uchwytu.

**Światło.** Cztery kawałki taśmy po 5 cm, cięte na znacznikach, po jednym na
środku każdej wewnętrznej ściany ramy kapelusza, połączone równolegle: `+`
razem, `-` razem. Nie trzeba obchodzić całej ramy: dla taśmy 8 W na metr
cztery kawałki pobierają około 0,3 A, cały obwód 0,8 A (sprawdzić moc na metr
swojej taśmy).

Żadnych adresowalnych diod RGB (WS2812, „NeoPixel") do tego światła. Ich biel
składa się z trzech wąskich pasm, czerwonego, zielonego i niebieskiego: fiolka
i drukowana skala, zrobione tak, by wyglądały podobnie w ciągłym białym
świetle, nie porównują się już tak dobrze. A ich ściemnianie sieka światło,
co zostawia pasy na zdjęciach.

**Okablowanie.**

1. `+` kawałków do 5 V.
2. `-` kawałków do drenu MOSFET-a; źródło MOSFET-a do GND, tej samej GND co
   płytka.
3. Bramka MOSFET-a do pinu światła (GPIO14 na Freenove, GPIO1 / D0 na XIAO)
   przez rezystor 220 Ω, a 10 kΩ między bramką a GND: trzyma światło
   wyłączone podczas startu płytki.

Moduł przekaźnika 5 V zamiast MOSFET-a też działa (pakiet `light-relay`,
§3.5); a płytka zasilania z `pcb/` ma własny MOSFET.

Unikać modułów „IRF520": ten MOSFET jest zrobiony na 10 V na bramce, przy
3,3 V płytki przewodzi słabo. Trzymać światło na 100 %: ściemniona dioda
migocze i zostawia pasy na zdjęciach.

**Firmware.** Gotowy obraz (§4) albo YAML z czterech pakietów:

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

**Co się otrzymuje.** Strona urządzenia robi wszystko: ustawienie
stanowiska, kalibrację, liczniki czasu, pomiar, historię (§5 i §6). Home
Assistant otrzymuje wartości, ze swoimi encjami i kartą Lovelace (§7). Czego
brakuje bez opcji: obywania się bez telefonu (ekran i przyciski), słyszenia
końca odliczania (dźwięk), oderwania od gniazdka (akumulator).

## 3. Opcje

Każdą opcję dodaje się osobno: jeden pakiet ESPHome (linia w YAML), kilka
przewodów, a dla tych widocznych część lub opcja modelu CAD.

| Opcja | Co daje | Części | Pakiet ESPHome | CAD |
|---|---|---|---|---|
| [Czujnik szuflady](#31-czujnik-szuflady-czy-szuflada-jest-zamknięta) | brak pomiaru przy otwartej szufladzie; pomiar rusza po jej zamknięciu | kontaktron i magnes | `sled-switch` | gniazda w kapturze i szufladzie (`sled_switch`) |
| [Ekran](#33-ekran) | odczyt testu i wartości na urządzeniu | OLED I2C 0,96", 0,91" lub 1,3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | pokład `09` i panel `10` (`deck_screen`) |
| [Przyciski](#34-przyciski) | wybór testu, uruchamianie liczników i pomiar bez telefonu | od 1 do 3 przycisków lub pokrętło | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | panel `10` (`deck_buttons`) |
| [Akumulator](#35-akumulator-i-ładowanie) | bez gniazdka | LiPo 1S, ładowarka, przetwornica 5 V | `battery` | koszyk `11` i gniazdo ładowania (`deck_battery`) |
| [Dźwięk](#36-dźwięk-pisk-lub-głos) | usłyszeć koniec odliczania | pasywny brzęczyk albo wzmacniacz I2S i głośnik | `buzzer`, `speaker`, `voice-fr`, `voice-en` | pokład `09` (`deck_sound`) |
| [Dioda stanu](#37-dioda-stanu) | stan jednym spojrzeniem | jedna adresowalna dioda RGB | `led-rgb` | panel `10` (`deck_leds`) |
| [Karta pamięci](#38-karta-pamięci) | przechowywanie zdjęć kalibracji i ostatnich pomiarów | karta micro-SD | `sd-card-freenove`, `sd-card-xiao` | |

Opcje modelu CAD (`sled_switch`, `deck_...`) wybiera się przy uruchamianiu
skryptu generującego części, zobacz [`cad/README.md`](../../cad/README.md).
Pliki w repozytorium odpowiadają wartościom domyślnym: czujnik szuflady,
ekran 0,96", trzy przyciski, jedna dioda, brzęczyk, akumulator.

### 3.1 Czujnik szuflady: czy szuflada jest zamknięta?

Czujnik mówi, czy szuflada jest wsunięta do końca. Przy otwartej szufladzie
pomiar jest odrzucany; gdy szuflada zamyka się na fiolce, która czekała na
swój licznik, pomiar rusza sam (ustawienie *Mierz po zamknięciu szuflady*:
nigdy, gdy fiolka jest gotowa, za każdym razem).

![Czujnik szuflady](../img/sled-switch.png)

*Urządzenie widziane od tyłu i od spodu. 1: kontaktron w swoim gnieździe.
2: rowek na jego przewody. 3: magnes pod dnem szuflady.*

**Części**: szklany kontaktron 2 x 14 mm, normalnie otwarty, o czułości
10-15 AT: typowa część to MKA-14103, sprzedawany w paczkach; od Littelfuse
FLEX-14-10-15, z bardziej giętkimi wyprowadzeniami. Neodymowy magnes krążek
10 x 2 mm; dwa cienkie przewody.

**Montaż.**

1. Przykleić magnes w okrągłym gnieździe pod dnem szuflady, przy jej tylnej
   krawędzi. Nie może wystawać: szuflada ślizga się po stole.
2. Kontaktron siedzi w gnieździe tylnej ściany kaptura. Gniazdo jest otwarte
   na zewnątrz i zamknięte od strony komory: ściana pozostaje światłoszczelna.
   Skrócić wyprowadzenia do 3 mm i do każdego przylutować przewód: szkło
   trafia na środek gniazda, co zostawia to miejsce z każdej strony. Przewód z
   dolnego wyprowadzenia wraca do góry nad szkłem. Nigdy nie zginać
   wyprowadzenia tuż przy szkle (przytrzymać je szczypcami między szkłem a
   zgięciem): szkło pęka.
3. Oba przewody idą w górę rowkiem, po kapturze, potem po kapeluszu,
   przechodzą pod fartuchem pokładu i docierają do pokrywy. Czarna taśma na
   nich je trzyma.
4. Jeden przewód do pinu czujnika, drugi do GND.

**Przed klejeniem** sprawdzić multimetrem (ciągłość), że czujnik zwiera przy
wsuniętej szufladzie i rozwiera, gdy wysunie się ją o centymetr lub dwa. Jeśli
nie zwiera, wcisnąć kontaktron do dna gniazda albo wziąć większy magnes
(`mag_d`).

Czujnik mówi, że szuflada jest wsunięta, a nie że jest zamknięta co do
milimetra: według obliczeń zwiera kilka milimetrów przed ogranicznikiem. Jeśli
pozostaje zwarty zbyt daleko, mniej czuły kontaktron (15-20 AT) zmniejsza ten
margines.

**Pin**: domyślnie pin przycisku C (GPIO42 na Freenove, GPIO4 na XIAO), więc
z czujnikiem najwyżej dwa przyciski. Dać mu inny wolny pin przez `sled_pin`.
Nie GPIO0: czujnik zwarty przy włączeniu nie pozwoliłby płytce wystartować.

**CAD**: `sled_switch` = 1 (domyślnie) wycina gniazdo kontaktronu, rowek i
gniazdo magnesu; 0 zostawia kaptur i szufladę gładkie. Wymiary idą za
własnymi częściami: `reed_l`, `reed_w`, `reed_depth` dla kontaktronu, `mag_d`,
`mag_t` dla magnesu, `sw_off`, by przesunąć całość wzdłuż ściany. Mikrostyk
też działa po stronie firmware, ale nic nie jest dla niego narysowane.

> Położenie magnesu względem kontaktronu jest obliczone (magnes jest 7 mm
> przed kontaktronem i 3,5 mm pod dnem jego gniazda), nie wypróbowane: stąd
> sprawdzenie multimetrem. Magnes 8 x 2 mm jest bliżej granicy.

### 3.2 Górny pokład

Ekran, przyciski, dioda i dźwięk montuje się na **pokładzie** (`09`), osłonie
stojącej na pokrywie nad elektroniką, i na jego **panelu** (`10`), przykręconym
na górze. Pokład zakrywa też akumulator. Bez niego płytka po prostu zostaje w
uchwycie, na wierzchu.

![Górny pokład, widok rozstrzelony](../img/top-deck-exploded.png)

Nic do klejenia: pokład trzyma się fartuchem wokół kapelusza, panel czterema
wkrętami samogwintującymi M3 x 8. Wszystko okablowuje się na panelu, płasko
na stole, przed przykręceniem. Szesnaście paneli gotowych do druku jest w
`cad/exports/stl/panels/`: każdy ekran (brak, 0,96", 0,91", 1,3") z 0 do 3
przycisków. Zmierzyć swój moduł ekranu przed drukiem: płytki tych małych
ekranów różnią się w zależności od producenta.
Cztery kolejne mają pokrętło zamiast przycisków (`panel_*_knob.stl`).

### 3.3 Ekran

Mały ekran OLED I2C pokazuje wybrany test, liczniki czasu i wartość.

![Ekran 0,96"](../img/screen-096.png)

| Moduł | Pakiet | CAD |
|---|---|---|
| 0,96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0,91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1,3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Okablowanie**: VCC do 3V3, GND, SDA i SCL (GPIO21 / GPIO47 na Freenove,
GPIO5 / GPIO6 na XIAO).

**CAD**: płytkę ekranu 0,96" przykręca się pod okienkiem przez jej cztery
otwory (rozstaw 20 x 22 mm) do czterech słupków o wysokości jej szkła,
wkrętami M2 x 4: szkło opiera się o panel. Pozostałe ekrany siedzą w małej
ramce pod okienkiem, trzymają je dwie krople kleju.

### 3.4 Przyciski

Jeden, dwa lub trzy przyciski, albo pokrętło, żeby wszystko zrobić bez
telefonu: wybrać test, uruchomić licznik, zmierzyć. Co robi każde naciśnięcie,
opisuje §6.

**Części**: przyciski podłączone między swoim pinem a GND (podciąganie jest
wewnętrzne). Mechaniczne przełączniki klawiaturowe (typu Cherry MX) to dobry
wybór: wpinają się w panel i przyjmują nasadkę klawisza. Okrągłe przyciski
panelowe 12 mm też działają (`deck_button_type` = 2). Pokrętło to enkoder
obrotowy z przyciskiem (EC11, KY-040), zamiast przycisków.

**Pokrętło na panelu** (`deck_button_type` = 3, domyślnie): jego tuleja
przechodzi przez otwór 7,4 mm, a nakrętka dokręca je od góry. Pod spodem
płytki pierścień przyjmuje jego mały występ przeciwobrotowy, jakkolwiek jest
obrócone (`enc_lug_r`, 6 mm od osi: sprawdź na swoim, albo odetnij występ i
ustaw `enc_lug_depth` = 0). Jego korpus schodzi 12 mm pod panel, nie dotykając
niczego w pokładzie.

![Panel z ekranem i pokrętłem, widok od spodu](../img/panel-knob.png)

*Widok od spodu. 1 słupki płytki ekranu, 2 płytka ekranu, 3 pokrętło, 4
pierścień jego występu wokół otworu tulei.*

**Podłączenie pokrętła.** Goły EC11 ma trzy piny z jednej strony i dwa z
drugiej. Z trzech środkowy (C) idzie do GND, a dwa pozostałe (A, B) do pinów
z tabeli; dwa piny z drugiej strony to przycisk, jeden do GND, a drugi do pinu
przycisku A. Rezystor niepotrzebny, podciąganie jest wewnętrzne. W module
KY-040: `CLK` to A, `DT` to B, `SW` przycisk, `GND` do GND, a `+` do 3,3 V,
nigdy do 5 V (jego rezystory podciągające podałyby 5 V na piny ESP32); `+`
może też zostać niepodłączony.

Jedno kliknięcie musi przesunąć o jeden test. Jeśli kliknięcie przeskakuje
test albo co drugi raz nic nie robi, ustawić `encoder_resolution`: `"1"`
(domyślnie) dla typowego EC11 z 20 kliknięciami i 20 impulsami na obrót oraz
dla KY-040, `"2"` dla EC11 z 30 kliknięciami i 15 impulsami. Jeśli lista
przewija się w odwrotną stronę, zamienić przewody A i B (albo `encoder_a_pin`
i `encoder_b_pin`).

| | Freenove | XIAO | Pakiet |
|---|---|---|---|
| Przycisk A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Pokrętło A / B (jego przycisk to przycisk A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

Na pierwszą próbę z Freenove bez lutowania, płytka na stole:
`button_a_pin: GPIO0` (przycisk BOOT płytki) z `buttons-1`. Gdy płytka jest w
uchwycie, ten przycisk jest pod spodem.

Trzyklawiszowego pada makr USB nie da się użyć: to klawiatura USB, a firmware
nie ma hosta klawiatury USB. Trzy przełączniki klawiaturowe podłączone do GPIO
dają to samo odczucie.

**CAD**: `deck_buttons` (0 do 3) i `deck_button_type`.

### 3.5 Akumulator i ładowanie

Na akumulatorze urządzenie stanie wszędzie. Pakiet `battery` podaje poziom
akumulatora i dołącza głęboki sen (pakiet `sleep`): urządzenie zasypia po
pięciu minutach bezczynności (`sleep_after`, do zmiany w menu, *Settings >
Sleep after*, lub na stronie), po wybraniu w menu *Power off* oraz gdy
akumulator jest rozładowany (`battery_empty`, 3,35 V). Budzi je przycisk A
(wciśnięcie pokrętła), więc potrzebny jest co najmniej jeden przycisk lub
pokrętło, na pinie RTC (od GPIO0 do GPIO21). Samo nigdy nie zasypia w trakcie
pomiaru, odliczania, gdy czeka fiolka, gdy na ekranie jest pytanie ani przy
otwartym menu. *Power off* usypia je mimo to, po potwierdzeniu: trwające
odliczania przepadają, jak przy każdym restarcie. Sam pakiet `sleep` daje
głęboki sen bez pomiaru akumulatora.

Podczas snu ESP32-S3 pobiera około dziesięciu µA, a ekran jest wyłączony, ale
to, co pozostaje zasilone, nadal pobiera prąd: dioda zasilania płytki, dioda
modułu przekaźnika, przetwornica, stabilizator ekranu (łącznie kilka mA).
Jeśli urządzenie ma leżeć tygodniami, odłącz akumulator wyłącznikiem.

![Pod pokładem](../img/top-deck-inside.png)

*Pokład otwarty: akumulator w swojej tacce, ładowarka za nim, jej gniazdo
USB-C w tylnej ściance, przetwornica przed płytką kamery, przekaźnik po prawej.*

**Akumulator**: płaski jednoogniwowy LiPo (3,7 V). Koszyk jest zrobiony na
103450 (52 x 35 x 10 mm, około 2000 mAh); `batt_l` i `batt_w` dopasowują go do
innego.

**Z płytką Freenove**, która nie ma ładowarki, potrzebne są dwa moduły:

- **ładowarka TP4056 USB-C, z zabezpieczeniem** (28 x 17,5 mm);
- **przetwornica 5 V**: MT3608 albo przetwornica ze stałym wyjściem 5 V co
  najmniej 1 A.

Okablowanie:

1. akumulator na `B+` i `B-` ładowarki;
2. `OUT+` i `OUT-` ładowarki na wejście przetwornicy;
3. wyjście przetwornicy na `5V` i `GND` płytki oraz na taśmę LED;
4. do poziomu: dwa rezystory 100 kΩ szeregowo między `B+` a GND, ich punkt
   środkowy na GPIO2.

> **Ustawić MT3608 przed podłączeniem płytki.** Jej wyjście jest regulowane i
> może osiągnąć 28 V: kręcić jej śrubką z multimetrem na wyjściu, aż pokaże
> 5,0 do 5,1 V, i dopiero wtedy podłączyć. Przetwornica ze stałym wyjściem nie
> wymaga ustawiania.

Unikać: modułów „power bank" na układzie IP5306. Wyłączają wyjście, gdy przez
około trzydzieści sekund pobór jest mniejszy niż 50 mA: uśpione urządzenie
straciłoby zasilanie, a przycisk A już by go nie obudził.

**Gdzie co idzie.** Z Freenove każdy moduł ma własną część przyklejoną na
pokrywie, wewnątrz wygrawerowanego obrysu, a łączy je korytko kablowe
(`deck_power` = 1, domyślnie):

![Zasilanie na pokrywie, widok z góry](../img/power-layout.png)

*Widok z góry, bez pokładu. 1 gniazdo USB-C (gniazdo ładowarki),
2 ładowarka, 3 akumulator, 4 przetwornica, 5 przekaźnik oświetlenia,
6 korytko na kable, 7 otwór na przewody taśmy LED, 8 płytka kamery.
Pomarańczowy: strona akumulatora (3,7 V); czerwony: 5 V; żółty: taśma LED;
niebieski przerywany: sterowanie przekaźnikiem. Każdy kolor to para przewodów
(`+` i GND), oprócz sterowania.*

![To samo w perspektywie](../img/power-modules.png)

- **Gniazdo USB-C**: gniazdo samej ładowarki. Wystaje nieco poza tylną
  ściankę kapelusza, w wycięcie pokładu otwarte od dołu: pokład zdejmuje się
  bez dotykania go. Przez nie wszystko jest zasilane i ładowane.
  (`usbc_panel` = 1 przywraca gniazdo panelowe we własnej części, `13`,
  podłączone do `IN+` / `IN-` ładowarki.)
- **Ładowarka**: w swojej kieszeni za akumulatorem, gniazdem do tyłu.
- **Przetwornica MT3608** (`14`, 30 x 17,5 mm): w ramce przed płytką kamery,
  pod panelem. Jej wejście (`VIN`, strona jej własnego gniazda USB-C, które
  pozostaje nieużywane) po lewej, w stronę ładowarki; wyjście po prawej;
  potencjometr do tyłu.
- **Przekaźnik** (`15`): na prawo od płytki kamery, piny `S + -` do przodu,
  złącze śrubowe do tyłu. Dla płytki z otworem w każdym rogu (przekaźnik
  JQC3F, `relay_holes` = 4): cztery słupki z kołkiem w każdym otworze; kropla
  kleju na gorąco trzyma ją na dobre. Jej wymiary pochodzą ze zdjęcia
  (26 x 34 mm, otwory 3 mm od krawędzi): **zmierz płytkę** przed wydrukiem
  części `15` (`relay_w`, `relay_l`, `relay_hole_edge`). Wąska płytka z
  transoptorem i dwoma otworami to `relay_holes` = 2.
- **Korytko na kable** (`16`): jedna część, zza akumulatora do przetwornicy i
  dalej do przekaźnika. Języczki trzymają przewody; wychodzą one górą ścianki
  tam, gdzie trzeba.
- **Przewody taśmy LED**: wchodzą na górę przez otwór 6 mm w pokrywie, tuż za
  złączem śrubowym przekaźnika (`led_cable` = 1), zamiast wychodzić z tyłu
  kapelusza.
- **Brzęczyk**: w swoim pierścieniu pod pokładem, 20 mm od prawej krawędzi:
  zostaje 3 mm nad przekaźnikiem.

**Okablowanie** (kolory z rysunku):

1. nic do podłączenia dla USB: gniazdo ładowarki jest gniazdem urządzenia;
2. akumulator do `B+` / `B-`;
3. `OUT+` / `OUT-` ładowarki do `VIN+` / `VIN-` przetwornicy, przez korytko;
4. `OUT+` / `OUT-` przetwornicy (ustawionej na 5,0-5,1 V przed podłączeniem
   czegokolwiek) do `5V` i `GND` płytki, przez korytko (te dwa piny są na końcu
   lewego rzędu, od strony USB); oraz do `+` / `-` przekaźnika i do jego
   styku `COM`;
5. styk `NO` przekaźnika do `+` taśmy; `-` taśmy do GND;
6. `S` przekaźnika do pinu oświetlenia (GPIO14 na Freenove);
7. dzielnik akumulatora na GPIO2, jak wyżej.

> **Z gniazdem panelowym** (`usbc_panel` = 1): jeśli z ładowarką USB-C i
> kablem C-C nic się nie dzieje, gniazdu brakuje rezystorów, które zgłaszają
> urządzenie ładowarce: użyj kabla A-C, który działa zawsze.

**Przekaźnik zamiast MOSFET-a.** Przekaźnik umie tylko włącz i wyłącz, i
klika przy każdym zdjęciu; jego cewka pobiera około 70 mA, gdy światło jest
włączone. W YAML pakiet `light-relay` zastępuje `light`. Większość tych
modułów włącza się, gdy ich wejście jest w stanie wysokim; jeśli twój włącza
się stanem niskim, ustawić `light_relay_inverted: "true"` i sprawdzić, że
puszcza przy pinie na 3,3 V: niektóre moduły 5 V pozostają włączone i
potrzebują wtedy tranzystora.

**Brzęczyk 12 x 8,5 mm** to najpewniej pasywny brzęczyk magnetyczny „12085"
16 omów: potrzebuje tranzystora (S8050 lub 2N2222, 1 kΩ w bazie, dioda 1N4148
równolegle do brzęczyka), a nie bezpośrednio pinu.

**Płytka główna** (`deck_power` = 2) mieści wszystko na jednej płytce
100 x 100 mm, w [`pcb/`](../../pcb/README.md): ładowarkę, przetwornicę,
odcinanie zasilania (po wyłączeniu prawie nic nie pobiera), światło, brzęczyk,
a także ekran i pokrętło, tuż pod panelem. Wszystko lutuje się lutownicą;
ładowarka i przetwornica pozostają modułami USB-C TP4056 i MT3608,
przylutowanymi na pinach. Płytkę kamery wpina się od spodu, a całość przykręca
na sześciu słupkach (`17`). Przewodami łączy się tylko akumulator i taśmę LED,
każde na swoim złączu. Ustawić przetwornicę na 5,2 V przed przylutowaniem i
sprawdzić biegunowość wtyczki akumulatora.

[**Lista elementów**](parts.pl.md)

![Płytka główna w obudowie](../img/power-board-case.png)

Firmware: `main-board` zastępuje `battery`, `sleep`, `power-latch` i `light`
(usunąć je, a także `light-relay`). Poziom akumulatora widać w prawym górnym rogu
ekranu, w *Settings > System*, w Home Assistant i na karcie; z `led-rgb` dioda
pokazuje go przy starcie (zielony, pomarańczowy, czerwony, biały na USB), a potem
miga na czerwono, gdy jest prawie pusty. To wartość szacunkowa. Wydrukować `09`, `10`, `11` i `17` z
`cad/exports/power-board/`; wydrukowany już kapelusz może zostać, różnią się
tylko jego wygrawerowane znaczniki. Pliki Gerber i lista elementów są gotowe,
ale żadna płytka nie została jeszcze wykonana: zobacz
[`pcb/README.md`](../../pcb/README.md).

**Z XIAO** żadnego modułu: płytka ma własną ładowarkę. Akumulator lutuje się
na pola `BAT+` i `BAT-` pod płytką i ładuje przez gniazdo USB-C płytki, powoli
(około 100 mA: jakieś dwadzieścia godzin dla 2000 mAh, wystarczy akumulator
500 do 1000 mAh). Ale na akumulatorze XIAO nie daje już 5 V: światło
potrzebuje własnej przetwornicy 5 V, między `BAT+` a `+` taśmy (ustawionej
wcześniej, jak wyżej). Dzielnik jest nadal potrzebny do poziomu, na GPIO9
(D10); z kartą pamięci ten pin jest zajęty: podać inny przez `battery_pin`.

Bez dzielnika pokazywany poziom nic nie znaczy, ale usypianie działa.

**CAD**: `deck_battery` = 1 (domyślnie) daje koszyk akumulatora, gniazdo
płytki ładowarki (`chg_board_l`, `chg_board_w`) i wycięcie na jej gniazdo z
tyłu pokładu; 2 daje sam koszyk, dla XIAO; 0 nic. Koszyk (`11`) przykleja się
na pokrywie, wewnątrz wygrawerowanego obrysu. Płytka ładowarki wsuwa się za
akumulator, gniazdem do tyłu; przewody akumulatora przechodzą przez szczelinę
w ściance między nimi, przewody do płytki nad prawą ścianką gniazda,
obniżoną w tym miejscu. Przetwornicę mocuje się obok taśmą dwustronną. Nie ma
wyłącznika głównego.

### 3.6 Dźwięk: pisk lub głos

- **Pasywny brzęczyk** (piezo bez generatora), pakiet `buzzer`: piszczy na
  koniec odliczania, dla przypomnień i przy każdym wyniku. GPIO3 na Freenove,
  GPIO43 (D6) na XIAO.
- **Głośnik**, pakiet `speaker`, zamiast brzęczyka: wzmacniacz I2S MAX98357A i
  mały głośnik (4 lub 8 omów, 28 mm). Urządzenie staje się odtwarzaczem
  multimediów Home Assistant, który może mu kazać powiedzieć „Jod jest gotowy
  do pomiaru" (§7).
- **Głos bez Home Assistant**, pakiety `voice-fr` i `voice-en`: ten sam
  głośnik, ze zdaniami zapisanymi w firmware.

Brzęczyk albo głośnik: jedno lub drugie. Na Freenove wzmacniacz używa pinów
gniazda karty pamięci: głośnik **albo** karta.

**CAD**: `deck_sound` = 1 (brzęczyk 12 mm) lub 2 (głośnik 28 mm): pierścień
pod górą pokładu, za otworami.

### 3.7 Dioda stanu

Jedna adresowalna dioda RGB pokazuje stan z daleka (kolory są w §6), pakiet
`led-rgb`. Freenove ma jedną na płytce (GPIO48), ale jest schowana pod
pokładem: żeby ją widzieć, podłączyć diodę w otworze panelu. Na XIAO: GPIO44
(D7).

Otwór panelu ma 5,2 mm (`led_d`): jest zrobiony dla adresowalnej diody
**przewlekanej 5 mm** (PL9823, APA106), wciśniętej od spodu. Piksel WS2812B na
małej okrągłej płytce (około 10 mm), przyklejony pod otworem, też działa.
Listwa 8 diod (51 x 10 mm) jest za długa dla domyślnego panelu: między ekranem
a trzecim przyciskiem zostaje 22 mm.

**Okablowanie**: 5 V, GND i wejście danych (DIN) na pin.

**Kolejność kolorów**: `rgb_led_order: RGB` dla diody przewlekanej 5 mm;
`GRB`, domyślnie, dla WS2812. Przy złej kolejności czerwony i zielony są
zamienione: wynik `ok` zaświeciłby się na czerwono.

**CAD**: `deck_leds` = 0, 1 lub 3 otwory.

### 3.8 Karta pamięci

Z kartą micro-SD (FAT32) urządzenie przechowuje zdjęcia każdej kalibracji i
ostatnie pomiary każdego testu (§6). Na Freenove idzie do gniazda płytki
(pakiet `sd-card-freenove`); na XIAO do gniazda płytki rozszerzeń Sense
(pakiet `sd-card-xiao`).

### 3.9 Piny i czego nie da się połączyć

Piny domyślne; każdy zmienia się podstawieniem (`light_pin`, `button_a_pin`,
`sled_pin`, `battery_pin`…), zobacz §4.

| Funkcja | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Światło | GPIO14 | GPIO1 (D0) |
| Ekran SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Przycisk A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Pokrętło A / B (jego przycisk to przycisk A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Czujnik szuflady | GPIO42 (pin przycisku C) | GPIO4 (pin przycisku C) |
| Brzęczyk | GPIO3 | GPIO43 (D6) |
| Dioda RGB | GPIO48 (na płytce) | GPIO44 (D7) |
| Pomiar akumulatora | GPIO2 | GPIO9 (D10) |
| Wzmacniacz I2S LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Karta pamięci | gniazdo płytki: GPIO38 / 39 / 40 | płytka rozszerzeń: GPIO7 / 8 / 9 / 21 |

Czego nie da się połączyć:

- czujnika szuflady i trzeciego przycisku (ten sam pin), chyba że czujnik
  dostanie inny pin;
- czujnika szuflady i pokrętła: styk B pokrętła jest na tym samym pinie. Dać
  czujnikowi szuflady inny przez `sled_pin`, na przykład pin pomiaru
  akumulatora, gdy poziom nie jest mierzony (GPIO2 na Freenove; GPIO9 na XIAO,
  który zajmuje też karta pamięci);
- brzęczyka i głośnika;
- na Freenove głośnika i karty pamięci (te same piny);
- na XIAO karta pamięci zajmuje D8 do D10: na tych pinach ani głośnika, ani
  pomiaru akumulatora.

ESPHome ostrzega, że GPIO3 (brzęczyk Freenove) to pin konfiguracyjny
(strapping): nieszkodliwe dla wyjścia, które w spoczynku jest w stanie niskim.

### 3.10 Lista części, z oznaczeniami

Dla płytki głównej (`deck_power` = 2) jest osobna lista: [**Lista elementów**](parts.pl.md).

Oznaczenia zanotowane w grudniu 2026. Części bez marki (ekrany, moduły
ładowarek, taśmy) zmieniają się w zależności od sprzedawcy: sprawdzić ich
wymiary przed drukiem. Żadna nie została jeszcze wypróbowana z urządzeniem.

**Zestaw minimalny**

| Część | Oznaczenie | Ilość | Uwagi |
|---|---|---|---|
| Płytka z kamerą | Freenove ESP32-S3-WROOM CAM, nr **FNK0085**; lub Seeed Studio XIAO ESP32S3 Sense, nr **113991115** | 1 | Wariant 16 MB Freenove (FNK0085B) też działa. XIAO Sense przychodzi z kamerą i płytką micro-SD; jej czujnik to OV2640 lub OV3660, zależnie od partii |
| Taśma LED | biała taśma COB („FCOB") **5 V**, 320 LED/m, CRI 90 lub więcej, 4000 K, szerokość 8 mm; na przykład SuperLightingLED FSLDRCOB-5V | 20 cm | cztery kawałki po 5 cm |
| MOSFET | **IRLZ44N** (obudowa TO-220); lub gotowy do podłączenia moduł „dual AOD4184" (34 x 17 mm), przełączany 3,3 V | 1 | żadnego modułu IRF520 |
| Rezystory | 220 Ω i 10 kΩ, 1/4 W | 1 + 1 | z IRLZ44N |
| Szare wzorce | neutralna szara tektura 18 % (szara karta fotograficzna) | 2 kwadraty 20 mm | |
| Filament | czarny matowy na kaptur, szufladę i kapelusz; biały matowy na płytki; naturalny lub biały na dyfuzor 0,8 mm | | PLA lub PETG |
| Zasilanie | ładowarka USB 5 V, 1 A lub więcej, i jej kabel USB-C | 1 | |
| Uchwyt płytki | wkręty samogwintujące M3 x 8; filament 1,75 mm | 2 wkręty, 2 kawałki po 6 mm | docisk płytki Freenove; kołki ustalające uchwytu |

**Opcje**

| Opcja | Część | Oznaczenie | Ilość |
|---|---|---|---|
| Czujnik szuflady | kontaktron | **MKA-14103**, klasa 10-15 AT; lub Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | magnes | neodym N35, krążek 10 x 2 mm | 1 |
| Górny pokład | wkręty panelu | M3 x 8 samogwintujące | 4 |
| Ekran | moduł OLED I2C z 4 pinami | 0,96" SSD1306 128x64; lub 0,91" SSD1306 128x32; lub 1,3" SH1106 128x64 | 1 |
| Przyciski | przełączniki klawiaturowe | Cherry MX lub zgodne (Gateron, Kailh), montaż na płycie, z nasadkami | 1 do 3 |
| | lub okrągłe przyciski | **PBS-33B** (otwór 12 mm) | 1 do 3 |
| | lub pokrętło | enkoder EC11 lub moduł KY-040 (nakrętką na panelu, `deck_button_type` = 3) | 1 |
| Akumulator | akumulator | LiPo **103450**, 3,7 V, 2000 mAh, z układem zabezpieczającym; na przykład Jauch LP103450JH+PCM+PTC | 1 |
| | ładowarka (Freenove) | **moduł TP4056 USB-C z zabezpieczeniem** (układy TC4056A i DW01A), 28 x 17,5 mm: jego gniazdo jest gniazdem urządzenia | 1 |
| | przetwornica 5 V | moduł **MT3608** z wejściem USB-C, 30 x 17,5 mm (do ustawienia), lub przetwornica ze stałym 5 V, 1 A lub więcej | 1 |
| | gniazdo panelowe | **wpinane żeńskie gniazdo USB-C, 2 przewody** (otwór 13,5 x 5,45 mm, kołnierz 17,7 x 9,4 mm) (tylko z `usbc_panel` = 1) | 1 |
| | zamiast MOSFET-a | **płytka przekaźnika 5 V, 1 kanał**, z otworem w każdym rogu (przekaźnik JQC3F-05VDC-C, piny S + -); lub wąska z transoptorem (SRD-05VDC-SL-C, 35,2 x 16,2 mm, piny V G T, `relay_holes` = 2) | 1 |
| | dzielnik | rezystory 100 kΩ | 2 |
| Dźwięk | brzęczyk | TDK **PS1240P02BT**: pasywne piezo 12,2 x 6,5 mm, podłączone wprost do pinu | 1 |
| | lub brzęczyk „12085" | pasywny brzęczyk magnetyczny 12 x 8,5 mm, z tranzystorem S8050 lub 2N2222, 1 kΩ i diodą 1N4148 | 1 |
| | lub wzmacniacz i głośnik | wzmacniacz I2S **MAX98357A** (Adafruit 3006) i głośnik 28 mm, 8 Ω, 2 W | 1 + 1 |
| Dioda stanu | adresowalna dioda 5 mm | **PL9823-F5** lub **APA106-F5** (z `rgb_led_order: RGB`) | 1 |
| Karta pamięci | micro-SD | najwyżej 32 GB, sformatowana w FAT32 | 1 |

Dwie pułapki: pasywne brzęczyki elektromagnetyczne 16 Ω (często oznaczone
„12085") pobierają za dużo dla pinu, potrzebują tranzystora; i nie wolno
używać akumulatora bez układu zabezpieczającego.

## 4. Instalacja firmware

**Gotowy obraz.** Wydania zawierają cztery obrazy (`freenove-oled096`,
`freenove-oled091`, `xiao-oled096`, `xiao-oled091`), każdy z ekranem, trzema
przyciskami i brzęczykiem (na Freenove dodatkowo dioda stanu i karta pamięci).
To, co nie jest podłączone, jest ignorowane.

1. Podłączyć płytkę przez USB, otworzyć <https://web.esphome.io> (Chrome lub
   Edge), *Connect*, *Install*, wybrać `reef-colorimeter-<image>.factory.bin`.
2. Podać mu swoje Wi-Fi na tej stronie albo pominąć: urządzenie otworzy wtedy
   swój punkt dostępowy `reef-colorimeter-xxxxxx`, a jego strona będzie pod
   <http://192.168.4.1>.
3. Home Assistant je wykrywa; panel ESPHome proponuje je *przyjąć* (adopt) i
   zapisuje poniższy YAML.

**Własny YAML.** Skopiować [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
i zostawić linie tego, co zostało podłączone. Pakiety opcji opisuje §3. Każdy
to krótki komentowany plik w `esphome/packages/`: otworzyć jeden, żeby
zobaczyć, co robi opcja, i ją zmienić (melodie, czasy naciśnięć, kolory
diody…).

## 5. Pierwsza konfiguracja

Otworzyć stronę urządzenia: `http://<jego adres>/`.

**Stanowisko** (raz). Włożyć białą płytkę fiolki do komory. Zrobić zdjęcie,
potem umieścić na nim okrąg fiolki, białą strefę i pola wzorcowe (szare
wzorce). Przycisk ekspozycji szuka ustawienia kamery, które daje białej strefie
właściwy poziom, i blokuje je dla wszystkich kolejnych zdjęć. Zapisać.
*Clear the exposure* usuwa ją, aby zacząć od nowa.

**Kalibracja** (raz na test; ponownie mniej więcej raz w roku albo gdy zmieniło
się światło). Wybrać test, wsunąć płytkę kalibracyjną z kartą zestawu i ją
sfotografować; dopasować ramkę do karty (pola barw są rozmieszczone według
katalogu, poprawić w razie potrzeby) i odczytać kolory; włożyć z powrotem
**pustą** płytkę fiolki i ją sfotografować. Opcjonalnie: fiolki o znanej
wartości zastępują drukowaną kartę.

**Ustawienia.** Akwarium reeftank, automatyczne wysyłanie, czasy reakcji,
przypomnienia, dźwięki. Przyciski i mały ekran są tam odtworzone, żeby
wypróbować je przed okablowaniem.

## 6. Codzienne użytkowanie

### Liczniki czasu reakcji

Każdy test ma swój czas oczekiwania między ostatnim odczynnikiem a odczytem (z
katalogu; własny wpisać w *Ustawieniach*). Uruchomić licznik testu przy
dodaniu jego ostatniego odczynnika. Kilka działa naraz:

> Przygotowuję jod (20 min) i uruchamiam jego licznik. Minutę później
> przygotowuję azotany (9 min) i uruchamiam ich licznik. Po 10 min urządzenie
> piszczy: **NO3 gotowe**. Idą do komory jako pierwsze. Po 20 min:
> **I gotowy**.

Gdy reakcja się kończy, urządzenie piszczy, dioda pulsuje na żółto, ekran i
karta pokazują test i go wybierają. Jeśli zostanie nieodczytany, urządzenie
przypomina co minutę (domyślnie pięć razy).

![Liczniki czasu](../img/page-timers.png)

### Pomiar i rozpoznawanie testu

Wybrać test albo zostawić **AUTO**: fiolka jest odczytywana na każdej
skalibrowanej skali, a urządzenie zostawia testy, do których pasuje jej kolor.

- Jeden możliwy test (pomarańcz jodu): ten.
- Kilka testów o tym samym odcieniu (jasny fiolet to azotyny **albo**
  azotany): jeśli tylko fiolka jednego z nich czekała na swój licznik, to ten.
  W przeciwnym razie urządzenie **pyta**: wymienia możliwe testy z wartością,
  jaką dałby każdy.
- Żadna skala nie pasuje: najbliższa jest zgłaszana jako błąd i nic nie jest
  wysyłane.

Każdy wynik to `ok`, `warning` lub `error`; domyślnie wysyłany jest tylko
`ok`.

### Trzy zabezpieczenia

- **Pusta komora.** Przy każdej kalibracji urządzenie zapamiętuje, jak wygląda
  płytka bez fiolki. Pomiar, który znajduje to samo, odpowiada „brak fiolki"
  zamiast wartości (ustawienie *Pusta komora*, 0 je wyłącza).
- **Reakcja zakończona?** Z *Odczytaj ponownie po* (na przykład 30 s) kolor
  jest odczytywany drugi raz: wartością jest drugi odczyt, a kolor, który w
  międzyczasie się zmienił, zamienia wynik w `warning` („kolor jeszcze się
  zmienia"), który nie jest wysyłany. Domyślnie wyłączone: o tyle wydłuża
  pomiar.
- **Czujnik szuflady** (opcja z §3.1). Brak pomiaru przy otwartej szufladzie.
  Gdy szuflada zamyka się na fiolce, która czekała na swój licznik, pomiar
  rusza sam (*Mierz po zamknięciu szuflady*: nigdy, gdy fiolka jest gotowa, za
  każdym razem).

### Karta pamięci

Z kartą micro-SD (opcja z §3.8) urządzenie przechowuje na niej zdjęcia
**każdej kalibracji** (karta zestawu, pusta płytka) wraz z jej plikiem oraz
**ostatnie pomiary każdego testu** (domyślnie 20) wraz ze zdjęciem i pełnymi
szczegółami odczytu. Można je zobaczyć w zakładce *Debug* strony albo
odczytać kartę na komputerze (`reef-colorimeter/measurements/<test>/`,
`.../calibrations/<test>/`). Bez karty nic się nie zmienia: pamięć flash
przechowuje to, czego urządzenie potrzebuje, i ostatnie 10 pomiarów
wszystkich testów.

### Ekran i przyciski

| | 1 przycisk | 2 przyciski | 3 przyciski | pokrętło |
|---|---|---|---|---|
| Następny test | krótkie naciśnięcie | A krótko | A krótko | obrót |
| Poprzedni test | | | A długo | obrót |
| Pomiar / potwierdzenie | długie naciśnięcie (0,7 s) | B krótko | B krótko | naciśnięcie |
| Start / stop licznika pokazanego testu | podwójne naciśnięcie | B długo | C | długie naciśnięcie |
| Wstecz (porzucić pytanie, odrzucić gotową fiolkę, wrócić do AUTO) | 3 s | A długo | B długo | 3 s |

**Po wyniku**, gdy Home Assistant odpowie (sekunda lub dwie, zobacz
[Zapis wartości, dozowanie wspomagane](#zapis-wartości-dozowanie-wspomagane)),
ekran dodaje trend względem wartości poprzedniej: `ppb -10 (60)` czyta się
„o 10 mniej niż 60 ostatnim razem". Gdy pompa dozująca proponuje inną dawkę,
dolna linia mówi `OK: dose 2.1>2.5`. **OK** otwiera wtedy pytanie (pompa,
dawka, którą by przyjęła); **ponowne OK ją stosuje**. Każdy inny przycisk albo
dwie minuty bez odpowiedzi zostawiają pompę bez zmian: propozycja czeka w Home
Assistant. Gdy nie ma na co odpowiadać (`dose 2.1 confirmed`,
`suspect: test again` albo brak pompy dla tego parametru), każdy przycisk
potwierdza wynik jak wcześniej.

Dioda stanu: wyłączona, nic do zrobienia; niebieska, pomiar; pulsująca
żółta, fiolka jest gotowa; pulsująca fioletowa, pytanie: który test? albo
zastosować tę dawkę?; zielona, pomarańczowa, czerwona: wynik `ok`, `warning`,
`error`.

![Kolejność ekranów](../img/screen-flow.svg)

*Kolejność ekranów (z pokrętłem; dla przycisków zobacz tabelę powyżej).*

### Menu

Lista testów kończy się pozycją **MENU**; **OK** je otwiera. W menu:

| | 1 przycisk | 2 przyciski | 3 przyciski | pokrętło |
|---|---|---|---|---|
| Następna / poprzednia linia | krótko | A krótko | A krótko / A długo | obrót |
| Otwórz, wykonaj | długo (0,7 s) | B krótko | B krótko | wciśnięcie |
| Poziom wyżej | podwójnie | B długo | C | długie wciśnięcie |
| Wyjście z menu | 3 s | A długo | B długo | 3 s |

Zamyka się samo po minucie bez naciśnięcia.

Z pokrętłem listy zatrzymują się na pierwszym i ostatnim wierszu; z przyciskami
zaczynają się od nowa.

![Mapa menu](../img/menu-map.svg)

*Strony menu. Zielony: wykonuje i wychodzi z menu. Pomarańczowy: wykonuje i zostaje. Szary: tylko informacja. `*`: z pakietem `sleep` lub `battery`. `< Back` wraca o poziom wyżej.*

![Strony menu](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, potem testy (powyżej 5 pogrupowane według marki)
├─ Timers         trwające (OK = anuluj), Start... aby uruchomić
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  wiek kalibracji, ! po roku
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       wersja, Restart
└─ Power off      głęboki sen, po potwierdzeniu (sleep / battery)
```

*My tests* usuwa test z przycisków i z menu, nie ruszając jego kalibracji;
strona też to ustawia (*Settings*, kolumna *On the device*). *Results >
Send waiting* od razu wysyła wartości czekające na Home Assistant, *Dose to
confirm* ponownie otwiera pytanie pompy. Kalibracja wymaga ułożenia pól
koloru na zdjęciu: menu podaje tylko adres strony. *Sleep after* i *Power
off* są dostępne tylko z pakietem `sleep` lub `battery`. Teksty ekranu są po
angielsku.

## 7. Home Assistant

**Encje**: ostatnia wartość, ostatni wynik, stan, liczniki czasu reakcji,
oczekujące wartości, przycisk *Zmierz*, kamera komory, światło komory (oraz
dioda, akumulator, głos, aktualizacja firmware z ich opcjami).

Z pakietem `sleep` lub `battery` przycisk *Power off* od razu usypia urządzenie,
bez potwierdzenia: trwające odliczania przepadają. Podczas pomiaru nic nie
robi. Uśpione urządzenie nie jest w sieci: budzi je tylko przycisk A
(naciśnięcie pokrętła), a nie Home Assistant.

Są tam też dwa ustawienia pakietu `sleep`: *Automatic sleep* (wyłączone:
urządzenie zasypia tylko na żądanie) i *Sleep after*, od 1 do 120 minut bez
aktywności. Zgadzają się z menu i stroną.

Czujnik *Status* przechodzi na `sleeping` tuż przed uśpieniem i zachowuje tę
wartość do przebudzenia; urządzenie, które znika bez uśpienia (brak zasilania), staje się *niedostępne*.

**Akcje** (`esphome.<nazwa>_...`): `measure` (test: identyfikator, `auto` lub
puste dla wybranego testu), `timer_start` (test, seconds: 0 = czas testu),
`timer_cancel`, `choose`, `discard`, `send_waiting`, `power_off`, `dose_answer` (advice:
identyfikator proponowanej dawki, jak podaje go `get_state`; apply: true, by
ustawić ją na pompie, false, by zostawić ją oczekującą), `get_state`.

**Zdarzenia**: `esphome.reef_colorimeter_measurement` (test, parameter, value,
unit, status, time) i `esphome.reef_colorimeter_timer` (event: started /
finished / reminder, test, label, name).

### Karta Lovelace

![Karta](../img/card-timers.png)

Ten przycisk otwiera kartę w **Marketplace** Twojego Home Assistant; potem
*Zainstaluj* i odśwież stronę:

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Przed Home Assistant 2026.11 ten sam przycisk otwiera HACS. Karta jest
repozytorium niestandardowym: potrzebne jest konto GitHub połączone z
Marketplace.

Ręcznie: skopiować `dist/reef-colorimeter-card.js` do `config/www/`, dodać
`/local/reef-colorimeter-card.js` jako zasób pulpitu (moduł JavaScript).

Karta sama znajduje kolorymetry w Home Assistant: ich nazwę, stronę i czujnik
stanu. Gdy jest ich kilka, pokazuje listę; aby ustawić ją na jednym z nich,
wybierz go w edytorze karty albo w YAML:

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # opcjonalne
```

Pokazuje liczniki czasu, uruchamia pomiar, pyta, gdy dwa testy mają ten sam
kolor, i pokazuje ostatni wynik z jego trendem i dawką, którą proponuje z
niego pompa (*Zastosuj* / *Nie teraz*, zobacz niżej).

Przycisk ⏻ u góry usypia urządzenie po potwierdzeniu (pakiet `sleep` lub
`battery`).

**Stanowisko i kalibracja z karty.** Przycisk ◎ otwiera te dwa ekrany strony w
oknie. Działają przez Home Assistant: także po HTTPS i poza domem, bez pytania
o hasło strony.

![Proponowana dawka na karcie](../img/card-dose.png)

### Zapis wartości, dozowanie wspomagane

Każda wartość jest zapisywana przez `reeftank.water_test` (akwarium, parametr,
wartość, data pomiaru): wskazać akwarium w YAML (`aquarium:`) albo w
*Ustawieniach*. Czujnik chemii reeftank to miejsce, z którego inne integracje
czytają ostatni test.

**Odpowiedź wraca do urządzenia.** W tym samym wywołaniu reeftank mówi, jak
wartość ma się do poprzedniej, i pyta pompy dozujące tego akwarium, co z niej
wynika: głowica ReefDose (integracja redsea) lub kanał Reefdoser EVO
(integracja aquamedic), albo głowica Chihiros (integracja reeftank), w **dozowaniu wspomaganym** dla tego parametru
przelicza swoją dawkę z nową wartością. Ekran, strona i karta Lovelace
pokazują wtedy:

- **trend**: o ile zmieniła się wartość, w górę czy w dół, i od jakiej
  wartości (z jej datą na stronie);
- dla każdej pompy jej **bieżącą dawkę i tę, którą proponuje** (na przykład
  2,1 → 2,5 mL dziennie), z uwagą, gdy zmiana została ograniczona przez własny
  limit pompy (domyślnie 20 %);
- albo **dawka potwierdzona**, gdy bieżąca dawka jest właściwa, albo
  **powtórz test**, gdy wartość nie pasuje do tego, co przewiduje historia
  pompy: na wątpliwej wartości nie proponuje się żadnej dawki.

![Proponowana dawka na stronie](../img/page-dose.png)

**Tak czy nie.** Bez twojej odpowiedzi nic się na pompie nie zmienia:

- **tak** (*Zastosuj* na stronie lub karcie, dwa razy OK na urządzeniu):
  dawka jest ustawiana na pompie przez `reeftank.dose_apply`, a urządzenie
  mówi, czy pompa ją przyjęła;
- **nie** (*Nie teraz*, każdy inny przycisk albo brak odpowiedzi): nic nie
  jest wysyłane. Propozycja czeka w Home Assistant, gdzie własny przycisk
  pompy *Zastosuj proponowaną dawkę* nadal działa, a *Zastosuj jednak* zostaje
  na stronie i karcie aż do następnego pomiaru tego parametru.

Propozycja, która nie jest już aktualna (w międzyczasie zapisano nowszy test,
na pompie ustawiono inną dawkę), jest odrzucana przy jej akceptacji: nic nie
jest stosowane, a urządzenie to zgłasza. Zmierzyć ponownie albo spojrzeć na
pompę w Home Assistant.

Czego potrzeba: integracji reeftank, redsea i aquamedic w wersji, która ma
poradę dawki (`reeftank.dose_advice` w *Narzędzia deweloperskie > Akcje*);
pompy umieszczonej w akwarium reeftank, w *dozowaniu wspomaganym* dla
parametru, ze znanym stężeniem i objętością wody; oraz, jak przy zapisie
wartości, urządzenia uprawnionego do wykonywania akcji Home Assistant (opcja
urządzenia w integracji ESPHome). Ze starszym reeftank wartość jest nadal
zapisywana, bez trendu z Home Assistant i bez dawki.

Bez Home Assistant urządzenie porównuje z ostatnią wartością, którą samo
zachowało dla tego parametru (strona o tym mówi); wartości czekają i są
wysyłane po ponownym połączeniu, a dawka jest wtedy pytana dla ostatniej.

Dla każdego innego celu automatyzacja na zdarzeniu
`esphome.reef_colorimeter_measurement` wywołuje wybraną akcję (na przykład
`redsea.record_measurement`). W YAML wyzwalacz `on_dose` komponentu mówi, co
odpowiedziała pompa i co stało się z propozycją (pisk, wypowiedziane zdanie:
zobacz `esphome/README.md`).

### Głos

Z pakietem `speaker` urządzenie jest odtwarzaczem multimediów Home Assistant.
Blueprint `homeassistant/reef_colorimeter_voice.yaml` wypowiada wybrane zdanie
(„Jod jest gotowy do pomiaru") na koniec każdego odliczania, dowolną syntezą
mowy, na dowolnym głośniku: urządzenia albo inteligentnym głośniku w pokoju,
jeśli urządzenie ma tylko brzęczyk.

Bez Home Assistant pakiety `voice-fr` i `voice-en` robią to samo ze zdaniami
zapisanymi w firmware („Nitrate is ready for the measurement"), po jednym na
typowy parametr. Głos to wolny syntezator, dość mechaniczny:
`tools/make_voice.py` generuje je ponownie, a pliki z `esphome/voice/` można
zastąpić własnymi.

### MQTT

Pakiet `mqtt` publikuje też wyniki (`<nazwa>/measurement`) i liczniki
(`<nazwa>/timer`).

## 8. Znane ograniczenia

- Nigdy nie próbowane na sprzęcie: kolejność kolorów dekodera JPEG (*Zamień
  czerwony i niebieski* w Ustawieniach, jeśli odczytane kolory są złe),
  zablokowana ekspozycja, czasy przycisków, dźwięk i wzmacniacz I2S wymagają
  potwierdzenia. Pakiet `speaker` i pozostałe opcje `test-all-options` zostały
  zwalidowane przez ESPHome, nie skompilowane.
- Pola skal i czasy reakcji z katalogu (jod 20 min, azotany 9 min) są
  oznaczone jako „niezweryfikowane"; azotyny nie mają czasu w katalogu: wpisać
  własny.
- Próg pustej komory, karta pamięci, czujnik szuflady i nagrany głos też
  jeszcze nie widziały sprzętu.
- Gniazda kontaktronu, magnesu i płytki ładowarki są narysowane według
  typowych wymiarów tych części, bez trzymania ich w ręku: zmierzyć swoje przed
  drukiem.
- Uchwyt płytki opiera się na wymiarach zmierzonych na jednej płytce Freenove;
  wymiary kamery (wysokość kwadratowej podstawy, średnica okrągłej części)
  odczytano ze zdjęć. Nie został jeszcze wydrukowany: spodziewać się poprawek po
  pierwszej próbie.
- Trend i proponowana dawka: sprawdzone z prawdziwym kodem trzech integracji w
  testowym Home Assistant (zapisana wartość, odpowiadające głowica ReefDose i
  kanał Reefdoser, dawka ustawiona na symulowanej pompie) oraz z symulowanym
  urządzeniem dla strony i karty; strona firmware kompiluje się, ale nigdy nie
  rozmawiała z prawdziwym Home Assistant i nigdy w ten sposób nie ustawiono
  dawki na prawdziwej pompie. Pierwsze sprawdzić na pompie.
- Strona domyślnie nie ma hasła (`username` / `password` w
  `reef_colorimeter:`). Każdy, kto może ją otworzyć, może zaakceptować
  proponowaną dawkę.

## 9. Rozwój

```
make -C test/host                    # colour reading, timers, buttons, simulated chamber
python3 tools/mock_device.py         # pretend device: the page on http://127.0.0.1:8765
python3 test/page/test_page.py       # the page in a browser (Playwright)
python3 test/page/test_card.py       # the Lovelace card, same
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # the assembly and use video (with Home Assistant and assisted dosing), one file per language (after freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
