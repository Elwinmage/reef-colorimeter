#!/usr/bin/env python3
"""Parts list of the main board, in the 8 languages of the documentation:
doc/<lang>/parts.<lang>.md (doc/en/parts.md in English).

Edit the texts here, not the pages. Every quantity and mark is compared with
fabrication/reef_colorimeter_power_bom.csv, written by generate_pcb.py: the
script stops, and writes nothing, when they differ.
"""
import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BOM = ROOT / "pcb/fabrication/reef_colorimeter_power_bom.csv"
LANGS = ["en", "fr", "de", "es", "it", "nl", "pl", "pt"]

# One text per language, in the order of LANGS. A single text is used for all.
T = {
    "title": ["Main board: parts list", "Carte principale : liste des composants", "Hauptplatine: Stückliste", "Placa principal: lista de componentes", "Scheda principale: elenco dei componenti", "Hoofdprint: onderdelenlijst", "Płytka główna: lista elementów", "Placa principal: lista de componentes"],
    "intro": [
        "Everything to buy for the main board. **Mark** is the name printed on the board, next to the place of the part.",
        "Tout ce qu'il faut acheter pour la carte principale. Le **repère** est le nom imprimé sur la carte, à côté de l'emplacement du composant.",
        "Alles, was für die Hauptplatine zu kaufen ist. Die **Kennung** ist der Name, der auf der Platine neben dem Platz des Bauteils steht.",
        "Todo lo que hay que comprar para la placa principal. La **marca** es el nombre impreso en la placa, junto al lugar del componente.",
        "Tutto ciò che serve acquistare per la scheda principale. La **sigla** è il nome stampato sulla scheda, accanto al posto del componente.",
        "Alles wat u voor de hoofdprint moet kopen. Het **merkteken** is de naam die op de print staat, naast de plaats van het onderdeel.",
        "Wszystko, co trzeba kupić do płytki głównej. **Oznaczenie** to nazwa nadrukowana na płytce obok miejsca elementu.",
        "Tudo o que é preciso comprar para a placa principal. A **marca** é o nome impresso na placa, junto ao lugar do componente."],
    "never": [
        "No board has been made yet: lay your parts on the [1:1 plan]({plan}), printed at 100 %, before ordering.",
        "Aucune carte n'a encore été fabriquée : posez vos composants sur le [plan à l'échelle 1:1]({plan}), imprimé à 100 %, avant de commander.",
        "Es wurde noch keine Platine hergestellt: Legen Sie Ihre Bauteile vor der Bestellung auf den [Plan 1:1]({plan}), gedruckt mit 100 %.",
        "Todavía no se ha fabricado ninguna placa: coloque sus componentes sobre el [plano a escala 1:1]({plan}), impreso al 100 %, antes de pedir.",
        "Nessuna scheda è ancora stata prodotta: appoggiare i componenti sulla [pianta in scala 1:1]({plan}), stampata al 100 %, prima di ordinare.",
        "Er is nog geen print gemaakt: leg uw onderdelen op het [plan op schaal 1:1]({plan}), afgedrukt op 100 %, voordat u bestelt.",
        "Żadna płytka nie została jeszcze wykonana: przed zamówieniem położyć elementy na [planie 1:1]({plan}), wydrukowanym w 100 %.",
        "Ainda não foi fabricada nenhuma placa: coloque os seus componentes sobre a [planta à escala 1:1]({plan}), impressa a 100 %, antes de encomendar."],
    "sheet": ["Same list as a [spreadsheet]({csv}) (in English).", "La même liste en [tableur]({csv}) (en anglais).", "Dieselbe Liste als [Tabelle]({csv}) (auf Englisch).", "La misma lista en [hoja de cálculo]({csv}) (en inglés).", "Lo stesso elenco come [foglio di calcolo]({csv}) (in inglese).", "Dezelfde lijst als [rekenblad]({csv}) (in het Engels).", "Ta sama lista jako [arkusz]({csv}) (po angielsku).", "A mesma lista em [folha de cálculo]({csv}) (em inglês)."],
    "qty": ["Qty", "Qté", "Anz.", "Cant.", "Qtà", "Aantal", "Szt.", "Qtd."],
    "part": ["Part", "Composant", "Bauteil", "Componente", "Componente", "Onderdeel", "Element", "Componente"],
    "mark": ["Mark", "Repère", "Kennung", "Marca", "Sigla", "Merkteken", "Oznaczenie", "Marca"],
    "note": ["To know", "À savoir", "Hinweis", "A saber", "Da sapere", "Goed om te weten", "Uwagi", "A saber"],
    "board": ["Where the marks are", "Où sont les repères", "Wo die Kennungen stehen", "Dónde están las marcas", "Dove si trovano le sigle", "Waar de merktekens staan", "Gdzie są oznaczenia", "Onde estão as marcas"],
    "more": ["Assembly, and what replaces the NDP6020P: [`pcb/README.md`]({pcb}).", "Montage, et par quoi remplacer le NDP6020P : [`pcb/README.md`]({pcb}) (en anglais).", "Zusammenbau und Ersatz für den NDP6020P: [`pcb/README.md`]({pcb}) (auf Englisch).", "Montaje, y qué sustituye al NDP6020P: [`pcb/README.md`]({pcb}) (en inglés).", "Montaggio, e che cosa sostituisce l'NDP6020P: [`pcb/README.md`]({pcb}) (in inglese).", "Montage, en wat de NDP6020P vervangt: [`pcb/README.md`]({pcb}) (in het Engels).", "Montaż oraz zamiennik NDP6020P: [`pcb/README.md`]({pcb}) (po angielsku).", "Montagem, e o que substitui o NDP6020P: [`pcb/README.md`]({pcb}) (em inglês)."],

    "s_mod": ["Modules", "Modules", "Module", "Módulos", "Moduli", "Modules", "Moduły", "Módulos"],
    "cam": ["**Freenove ESP32-S3-WROOM CAM** (FNK0085), with its pins", "**Freenove ESP32-S3-WROOM CAM** (FNK0085), avec ses broches", "**Freenove ESP32-S3-WROOM CAM** (FNK0085), mit Stiftleisten", "**Freenove ESP32-S3-WROOM CAM** (FNK0085), con sus pines", "**Freenove ESP32-S3-WROOM CAM** (FNK0085), con i suoi pin", "**Freenove ESP32-S3-WROOM CAM** (FNK0085), met pinnen", "**Freenove ESP32-S3-WROOM CAM** (FNK0085), z pinami", "**Freenove ESP32-S3-WROOM CAM** (FNK0085), com os seus pinos"],
    "cam_n": ["plugs under the board", "s'enfiche sous la carte", "wird unter der Platine eingesteckt", "se enchufa por debajo de la placa", "si innesta sotto la scheda", "wordt onder de print ingestoken", "wpina się pod płytkę", "encaixa por baixo da placa"],
    "oled": ["**OLED screen 0.96\"**, SSD1306, I2C, 24.7 x 27 mm", "**Écran OLED 0,96\"**, SSD1306, I2C, 24,7 x 27 mm", "**OLED-Display 0,96\"**, SSD1306, I2C, 24,7 x 27 mm", "**Pantalla OLED 0,96\"**, SSD1306, I2C, 24,7 x 27 mm", "**Schermo OLED 0,96\"**, SSD1306, I2C, 24,7 x 27 mm", "**OLED-scherm 0,96\"**, SSD1306, I2C, 24,7 x 27 mm", "**Ekran OLED 0,96\"**, SSD1306, I2C, 24,7 x 27 mm", "**Ecrã OLED 0,96\"**, SSD1306, I2C, 24,7 x 27 mm"],
    "oled_n": ["pins in the order GND VDD SCK SDA", "broches dans l'ordre GND VDD SCK SDA", "Stifte in der Reihenfolge GND VDD SCK SDA", "pines en el orden GND VDD SCK SDA", "pin nell'ordine GND VDD SCK SDA", "pinnen in de volgorde GND VDD SCK SDA", "piny w kolejności GND VDD SCK SDA", "pinos pela ordem GND VDD SCK SDA"],
    "chg": ["**TP4056 USB-C charger, with protection**, 17.5 x 28 mm", "**Chargeur TP4056 USB-C, avec protection**, 17,5 x 28 mm", "**Lader TP4056 USB-C, mit Schutzschaltung**, 17,5 x 28 mm", "**Cargador TP4056 USB-C, con protección**, 17,5 x 28 mm", "**Caricatore TP4056 USB-C, con protezione**, 17,5 x 28 mm", "**Lader TP4056 USB-C, met beveiliging**, 17,5 x 28 mm", "**Ładowarka TP4056 USB-C, z zabezpieczeniem**, 17,5 x 28 mm", "**Carregador TP4056 USB-C, com proteção**, 17,5 x 28 mm"],
    "chg_n": ["it must have both OUT and B pads", "doit avoir les pastilles OUT et B", "muss die Lötpunkte OUT und B haben", "debe tener los puntos OUT y B", "deve avere le piazzole OUT e B", "moet de soldeerpunten OUT en B hebben", "musi mieć pola OUT i B", "deve ter os pontos OUT e B"],
    "bst": ["**MT3608 step-up, USB-C version**, 17.5 x 30 mm", "**Élévateur MT3608, version USB-C**, 17,5 x 30 mm", "**Aufwärtswandler MT3608, USB-C-Ausführung**, 17,5 x 30 mm", "**Elevador MT3608, versión USB-C**, 17,5 x 30 mm", "**Elevatore MT3608, versione USB-C**, 17,5 x 30 mm", "**Omvormer MT3608, USB-C-versie**, 17,5 x 30 mm", "**Przetwornica MT3608, wersja USB-C**, 17,5 x 30 mm", "**Elevador MT3608, versão USB-C**, 17,5 x 30 mm"],
    "bst_n": ["**set it to 5.2 V before soldering it**", "**à régler sur 5,2 V avant de le souder**", "**vor dem Einlöten auf 5,2 V einstellen**", "**ajustarlo a 5,2 V antes de soldarlo**", "**regolarlo a 5,2 V prima di saldarlo**", "**op 5,2 V instellen voor het solderen**", "**przed wlutowaniem ustawić na 5,2 V**", "**regulá-lo para 5,2 V antes de o soldar**"],
    "cell": ["**LiPo cell 3.7 V, 2000 mAh** (103450)", "**Accu LiPo 3,7 V, 2000 mAh** (103450)", "**LiPo-Akku 3,7 V, 2000 mAh** (103450)", "**Batería LiPo 3,7 V, 2000 mAh** (103450)", "**Batteria LiPo 3,7 V, 2000 mAh** (103450)", "**LiPo-accu 3,7 V, 2000 mAh** (103450)", "**Akumulator LiPo 3,7 V, 2000 mAh** (103450)", "**Bateria LiPo 3,7 V, 2000 mAh** (103450)"],
    "cell_n": ["**check the polarity of its plug**: reversed, it destroys the charger", "**vérifier la polarité de sa prise** : inversée, elle détruit le chargeur", "**Polung des Steckers prüfen**: verpolt zerstört er den Lader", "**comprobar la polaridad de su conector**: invertida, destruye el cargador", "**controllare la polarità del connettore**: invertita, distrugge il caricatore", "**controleer de polariteit van de stekker**: omgekeerd vernielt hij de lader", "**sprawdzić biegunowość wtyczki**: odwrócona niszczy ładowarkę", "**verificar a polaridade da ficha**: invertida, destrói o carregador"],
    "strip": ["**White LED strip, 5 V**, COB, CRI 90 or more", "**Ruban LED blanc, 5 V**, COB, CRI 90 ou plus", "**Weißer LED-Streifen, 5 V**, COB, CRI ab 90", "**Tira LED blanca, 5 V**, COB, CRI 90 o más", "**Striscia LED bianca, 5 V**, COB, CRI 90 o più", "**Witte ledstrip, 5 V**, COB, CRI 90 of meer", "**Biała taśma LED, 5 V**, COB, CRI 90 lub więcej", "**Fita LED branca, 5 V**, COB, CRI 90 ou mais"],
    "strip_n": ["20 cm: 4 pieces of 5 cm in a square", "20 cm : 4 morceaux de 5 cm, en carré", "20 cm: 4 Stücke von 5 cm, im Quadrat", "20 cm: 4 trozos de 5 cm, en cuadrado", "20 cm: 4 pezzi da 5 cm, in quadrato", "20 cm: 4 stukken van 5 cm, in een vierkant", "20 cm: 4 kawałki po 5 cm, w kwadrat", "20 cm: 4 pedaços de 5 cm, em quadrado"],

    "s_res": ["Resistors", "Résistances", "Widerstände", "Resistencias", "Resistenze", "Weerstanden", "Rezystory", "Resistências"],
    "res_i": ["All 1/4 W, body 6.3 mm long. No direction.", "Toutes en 1/4 W, corps de 6,3 mm. Pas de sens de montage.", "Alle 1/4 W, Körper 6,3 mm lang. Keine Einbaurichtung.", "Todas de 1/4 W, cuerpo de 6,3 mm. Sin sentido de montaje.", "Tutte da 1/4 W, corpo di 6,3 mm. Nessun verso di montaggio.", "Allemaal 1/4 W, behuizing van 6,3 mm. Geen montagerichting.", "Wszystkie 1/4 W, korpus 6,3 mm. Kierunek dowolny.", "Todas de 1/4 W, corpo de 6,3 mm. Sem sentido de montagem."],
    "r100": ["**100 Ω**"], "r1k": ["**1 kΩ**"], "r10k": ["**10 kΩ**"], "r100k": ["**100 kΩ**"], "r200k": ["**200 kΩ**"],
    "r1k_n": ["R14 and R15 only with D1 and D2", "R14 et R15 seulement avec D1 et D2", "R14 und R15 nur mit D1 und D2", "R14 y R15 solo con D1 y D2", "R14 e R15 solo con D1 e D2", "R14 en R15 alleen met D1 en D2", "R14 i R15 tylko z D1 i D2", "R14 e R15 só com D1 e D2"],

    "s_cap": ["Capacitors", "Condensateurs", "Kondensatoren", "Condensadores", "Condensatori", "Condensatoren", "Kondensatory", "Condensadores"],
    "c100n": ["**100 nF ceramic**, 16 V or more, pitch 5 mm", "**100 nF céramique**, 16 V ou plus, pas de 5 mm", "**100 nF Keramik**, ab 16 V, Raster 5 mm", "**100 nF cerámico**, 16 V o más, paso de 5 mm", "**100 nF ceramico**, 16 V o più, passo 5 mm", "**100 nF keramisch**, 16 V of meer, steek 5 mm", "**100 nF ceramiczny**, 16 V lub więcej, raster 5 mm", "**100 nF cerâmico**, 16 V ou mais, passo de 5 mm"],
    "c100n_n": ["C7 only with D9", "C7 seulement avec D9", "C7 nur mit D9", "C7 solo con D9", "C7 solo con D9", "C7 alleen met D9", "C7 tylko z D9", "C7 só com D9"],
    "c100u": ["**100 µF electrolytic**, 10 V or more, 6.3 x 11 mm", "**100 µF chimique**, 10 V ou plus, 6,3 x 11 mm", "**100 µF Elko**, ab 10 V, 6,3 x 11 mm", "**100 µF electrolítico**, 10 V o más, 6,3 x 11 mm", "**100 µF elettrolitico**, 10 V o più, 6,3 x 11 mm", "**100 µF elektrolytisch**, 10 V of meer, 6,3 x 11 mm", "**100 µF elektrolityczny**, 10 V lub więcej, 6,3 x 11 mm", "**100 µF eletrolítico**, 10 V ou mais, 6,3 x 11 mm"],
    "plus": ["+ on the square pad", "+ sur la pastille carrée", "+ auf den eckigen Lötpunkt", "+ en el punto cuadrado", "+ sulla piazzola quadrata", "+ op het vierkante soldeerpunt", "+ na kwadratowe pole", "+ no ponto quadrado"],
    "c220u": ["**220 µF electrolytic**, 10 V, 6.3 x 11 mm", "**220 µF chimique**, 10 V, 6,3 x 11 mm", "**220 µF Elko**, 10 V, 6,3 x 11 mm", "**220 µF electrolítico**, 10 V, 6,3 x 11 mm", "**220 µF elettrolitico**, 10 V, 6,3 x 11 mm", "**220 µF elektrolytisch**, 10 V, 6,3 x 11 mm", "**220 µF elektrolityczny**, 10 V, 6,3 x 11 mm", "**220 µF eletrolítico**, 10 V, 6,3 x 11 mm"],
    "c220u_n": ["+ on the square pad; 11.5 mm high at most", "+ sur la pastille carrée ; 11,5 mm de haut au plus", "+ auf den eckigen Lötpunkt; höchstens 11,5 mm hoch", "+ en el punto cuadrado; 11,5 mm de alto como máximo", "+ sulla piazzola quadrata; alto al massimo 11,5 mm", "+ op het vierkante soldeerpunt; hoogstens 11,5 mm hoog", "+ na kwadratowe pole; wysokość najwyżej 11,5 mm", "+ no ponto quadrado; 11,5 mm de altura no máximo"],

    "s_dio": ["Diodes and LEDs", "Diodes et LED", "Dioden und LEDs", "Diodos y LED", "Diodi e LED", "Diodes en leds", "Diody i LED", "Díodos e LED"],
    "d4148": ["**1N4148**"], "d5819": ["**1N5819** (Schottky)"],
    "ring": ["ring on the K side", "anneau du côté K", "Ring auf der Seite K", "anillo del lado K", "anello dal lato K", "ring aan de kant K", "pasek po stronie K", "anel do lado K"],
    "d4148_n": ["ring on the K side; D8 only with D9", "anneau du côté K ; D8 seulement avec D9", "Ring auf der Seite K; D8 nur mit D9", "anillo del lado K; D8 solo con D9", "anello dal lato K; D8 solo con D9", "ring aan de kant K; D8 alleen met D9", "pasek po stronie K; D8 tylko z D9", "anel do lado K; D8 só com D9"],
    "red": ["**Red LED**, 3 mm", "**LED rouge**, 3 mm", "**LED rot**, 3 mm", "**LED roja**, 3 mm", "**LED rosso**, 3 mm", "**Rode led**, 3 mm", "**LED czerwona**, 3 mm", "**LED vermelho**, 3 mm"],
    "red_n": ["optional: charging", "facultatif : en charge", "optional: lädt", "opcional: cargando", "facoltativo: in carica", "optioneel: laadt", "opcjonalnie: ładowanie", "opcional: a carregar"],
    "green": ["**Green LED**, 3 mm", "**LED verte**, 3 mm", "**LED grün**, 3 mm", "**LED verde**, 3 mm", "**LED verde**, 3 mm", "**Groene led**, 3 mm", "**LED zielona**, 3 mm", "**LED verde**, 3 mm"],
    "green_n": ["optional: charged", "facultatif : charge finie", "optional: geladen", "opcional: cargada", "facoltativo: carica finita", "optioneel: geladen", "opcjonalnie: naładowany", "opcional: carregada"],
    "rgb": ["**RGB LED PL9823-F5**, 5 mm", "**LED RVB PL9823-F5**, 5 mm", "**RGB-LED PL9823-F5**, 5 mm", "**LED RGB PL9823-F5**, 5 mm", "**LED RGB PL9823-F5**, 5 mm", "**RGB-led PL9823-F5**, 5 mm", "**LED RGB PL9823-F5**, 5 mm", "**LED RGB PL9823-F5**, 5 mm"],
    "rgb_n": ["optional: state LED", "facultatif : LED d'état", "optional: Status-LED", "opcional: LED de estado", "facoltativo: LED di stato", "optioneel: statusled", "opcjonalnie: LED stanu", "opcional: LED de estado"],

    "s_tra": ["Transistors", "Transistors", "Transistoren", "Transistores", "Transistor", "Transistors", "Tranzystory", "Transístores"],
    "or": ["or", "ou", "oder", "o", "oppure", "of", "albo", "ou"],
    "ndp": ["**NDP6020P**, TO-220"],
    "ao": ["**AO3401A**, SOT-23"],
    "pmos_n": ["**one or the other, never both.** NDP6020P: top side, easy to solder, but no longer made. AO3401A: bottom side, tiny, still made", "**l'un ou l'autre, jamais les deux.** NDP6020P : dessus, facile à souder, mais plus fabriqué. AO3401A : dessous, minuscule, encore fabriqué", "**entweder oder, nie beide.** NDP6020P: Oberseite, leicht zu löten, aber nicht mehr hergestellt. AO3401A: Unterseite, winzig, noch hergestellt", "**uno u otro, nunca ambos.** NDP6020P: cara superior, fácil de soldar, pero ya no se fabrica. AO3401A: cara inferior, diminuto, aún se fabrica", "**l'uno o l'altro, mai entrambi.** NDP6020P: lato superiore, facile da saldare, ma non più prodotto. AO3401A: lato inferiore, minuscolo, ancora prodotto", "**het een of het ander, nooit beide.** NDP6020P: bovenkant, makkelijk te solderen, maar niet meer gemaakt. AO3401A: onderkant, piepklein, nog gemaakt", "**jeden albo drugi, nigdy oba naraz.** NDP6020P: wierzch płytki, łatwy do lutowania, ale już nieprodukowany. AO3401A: spód płytki, maleńki, nadal produkowany", "**um ou outro, nunca ambos.** NDP6020P: face superior, fácil de soldar, mas já não se fabrica. AO3401A: face inferior, minúsculo, ainda se fabrica"],
    "irl": ["**IRLZ44N**, TO-220"],
    "irl_n": ["with an L: not an IRFZ44N", "avec un L : pas un IRFZ44N", "mit L: kein IRFZ44N", "con L: no un IRFZ44N", "con la L: non un IRFZ44N", "met een L: geen IRFZ44N", "z literą L: nie IRFZ44N", "com L: não um IRFZ44N"],
    "npn": ["**PN2222A**, TO-92"],
    "npn_n": ["not a P2N2222A, whose pins are reversed", "pas un P2N2222A, ses pattes sont inversées", "kein P2N2222A, dessen Beine sind vertauscht", "no un P2N2222A, sus patas están invertidas", "non un P2N2222A, i cui piedini sono invertiti", "geen P2N2222A, daarvan zijn de pootjes omgekeerd", "nie P2N2222A, ma odwrócone nóżki", "não um P2N2222A, cujas pernas estão invertidas"],

    "s_con": ["Knob, buzzer and connectors", "Molette, buzzer et connecteurs", "Drehknopf, Summer und Steckverbinder", "Mando, zumbador y conectores", "Manopola, cicalino e connettori", "Draaiknop, zoemer en connectoren", "Pokrętło, brzęczyk i złącza", "Botão rotativo, besouro e conectores"],
    "ec": ["**EC11 encoder** with push button, vertical, 20 mm shaft", "**Encodeur EC11** à poussoir, vertical, axe de 20 mm", "**Drehgeber EC11** mit Taster, stehend, Achse 20 mm", "**Codificador EC11** con pulsador, vertical, eje de 20 mm", "**Encoder EC11** con pulsante, verticale, albero da 20 mm", "**Encoder EC11** met drukknop, staand, as van 20 mm", "**Enkoder EC11** z przyciskiem, pionowy, oś 20 mm", "**Codificador EC11** com botão, vertical, eixo de 20 mm"],
    "cap": ["**Knob cap**, pushed on the shaft of the encoder (6 mm)", "**Capuchon de molette**, à enfoncer sur l'axe de l'encodeur (6 mm)", "**Drehknopf-Kappe**, wird auf die Achse des Drehgebers gesteckt (6 mm)", "**Capuchón del mando**, se encaja en el eje del codificador (6 mm)", "**Cappuccio della manopola**, da infilare sull'albero dell'encoder (6 mm)", "**Dop van de draaiknop**, wordt op de as van de encoder gedrukt (6 mm)", "**Nasadka pokrętła**, wciskana na oś enkodera (6 mm)", "**Capa do botão rotativo**, encaixa no eixo do codificador (6 mm)"],
    "cap_n": ["**often supplied with the encoder**; same shaft shape (D or splined), 16 mm wide at most", "**souvent fourni avec l'encodeur** ; même forme d'axe (en D ou cranté), 16 mm de diamètre au plus", "**oft beim Drehgeber dabei**; gleiche Achsform (D oder gerändelt), höchstens 16 mm Durchmesser", "**a menudo incluido con el codificador**; misma forma de eje (en D o estriado), 16 mm de diámetro como máximo", "**spesso fornito con l'encoder**; stessa forma dell'albero (a D o zigrinato), diametro massimo 16 mm", "**vaak bij de encoder geleverd**; zelfde asvorm (D of gekarteld), hoogstens 16 mm doorsnede", "**często w zestawie z enkoderem**; ten sam kształt osi (D lub radełkowana), średnica najwyżej 16 mm", "**muitas vezes fornecida com o codificador**; mesma forma de eixo (em D ou estriado), 16 mm de diâmetro no máximo"],
    "bz": ["**Passive magnetic buzzer** 12 x 8.5 mm, 16 Ω", "**Buzzer magnétique passif** 12 x 8,5 mm, 16 Ω", "**Passiver magnetischer Summer** 12 x 8,5 mm, 16 Ω", "**Zumbador magnético pasivo** 12 x 8,5 mm, 16 Ω", "**Cicalino magnetico passivo** 12 x 8,5 mm, 16 Ω", "**Passieve magnetische zoemer** 12 x 8,5 mm, 16 Ω", "**Pasywny brzęczyk magnetyczny** 12 x 8,5 mm, 16 Ω", "**Besouro magnético passivo** 12 x 8,5 mm, 16 Ω"],
    "bz_n": ["pins 7.6 mm apart (some have 6.5 mm)", "pattes espacées de 7,6 mm (certains ont 6,5 mm)", "Stiftabstand 7,6 mm (manche haben 6,5 mm)", "patas a 7,6 mm (algunos tienen 6,5 mm)", "piedini a 7,6 mm (alcuni hanno 6,5 mm)", "pootjes 7,6 mm uit elkaar (sommige hebben 6,5 mm)", "rozstaw nóżek 7,6 mm (niektóre mają 6,5 mm)", "pernas a 7,6 mm (alguns têm 6,5 mm)"],
    "jst": ["**JST PH connector**, 2 pins, right angle (S2B-PH-K)", "**Connecteur JST PH**, 2 broches, coudé (S2B-PH-K)", "**JST-PH-Buchse**, 2-polig, gewinkelt (S2B-PH-K)", "**Conector JST PH**, 2 pines, acodado (S2B-PH-K)", "**Connettore JST PH**, 2 pin, ad angolo (S2B-PH-K)", "**JST PH-connector**, 2 pinnen, haaks (S2B-PH-K)", "**Złącze JST PH**, 2 piny, kątowe (S2B-PH-K)", "**Conector JST PH**, 2 pinos, em ângulo (S2B-PH-K)"],
    "jst_n": ["battery and light; with a wired plug for the strip", "accu et éclairage ; avec une prise câblée pour le ruban", "Akku und Licht; dazu ein Stecker mit Kabel für den Streifen", "batería y luz; con un conector con cables para la tira", "batteria e luce; con una spina cablata per la striscia", "accu en licht; met een stekker met draden voor de strip", "akumulator i światło; do tego wtyczka z przewodami do taśmy", "bateria e luz; com uma ficha com fios para a fita"],
    "h4": ["**Female header 1 x 4**, 2.54 mm, 8.5 mm high", "**Barrette femelle 1 x 4**, 2,54 mm, haute de 8,5 mm", "**Buchsenleiste 1 x 4**, 2,54 mm, 8,5 mm hoch", "**Tira hembra 1 x 4**, 2,54 mm, 8,5 mm de alto", "**Strip femmina 1 x 4**, 2,54 mm, alta 8,5 mm", "**Vrouwelijke header 1 x 4**, 2,54 mm, 8,5 mm hoog", "**Gniazdo 1 x 4**, 2,54 mm, wysokość 8,5 mm", "**Barra fêmea 1 x 4**, 2,54 mm, 8,5 mm de altura"],
    "h4_n": ["for the screen", "pour l'écran", "für das Display", "para la pantalla", "per lo schermo", "voor het scherm", "do ekranu", "para o ecrã"],
    "h20": ["**Female header 1 x 20**, 2.54 mm, 8.5 mm high", "**Barrette femelle 1 x 20**, 2,54 mm, haute de 8,5 mm", "**Buchsenleiste 1 x 20**, 2,54 mm, 8,5 mm hoch", "**Tira hembra 1 x 20**, 2,54 mm, 8,5 mm de alto", "**Strip femmina 1 x 20**, 2,54 mm, alta 8,5 mm", "**Vrouwelijke header 1 x 20**, 2,54 mm, 8,5 mm hoog", "**Gniazdo 1 x 20**, 2,54 mm, wysokość 8,5 mm", "**Barra fêmea 1 x 20**, 2,54 mm, 8,5 mm de altura"],
    "h20_n": ["for the camera board, soldered on the **bottom** side", "pour la carte caméra, soudées sur la face de **dessous**", "für das Kamera-Board, auf der **Unterseite** eingelötet", "para la placa de la cámara, soldadas en la cara **inferior**", "per la scheda della fotocamera, saldate sul lato **inferiore**", "voor het camerabord, aan de **onderkant** gesoldeerd", "do płytki kamery, lutowane od **spodu**", "para a placa da câmara, soldadas na face **inferior**"],
    "pin": ["**Male pin strip**, 2.54 mm, 10 pins", "**Barrette mâle**, 2,54 mm, 10 broches", "**Stiftleiste**, 2,54 mm, 10 Stifte", "**Tira macho**, 2,54 mm, 10 pines", "**Strip maschio**, 2,54 mm, 10 pin", "**Mannelijke header**, 2,54 mm, 10 pinnen", "**Listwa pinów**, 2,54 mm, 10 pinów", "**Barra macho**, 2,54 mm, 10 pinos"],
    "pin_n": ["cut one by one: 6 for the charger, 4 for the step-up", "à couper une par une : 6 pour le chargeur, 4 pour l'élévateur", "einzeln abtrennen: 6 für den Lader, 4 für den Wandler", "cortar de uno en uno: 6 para el cargador, 4 para el elevador", "da tagliare uno a uno: 6 per il caricatore, 4 per l'elevatore", "één voor één afknippen: 6 voor de lader, 4 voor de omvormer", "pociąć na pojedyncze: 6 do ładowarki, 4 do przetwornicy", "cortar um a um: 6 para o carregador, 4 para o elevador"],
    "jp": ["**Pin header 1 x 2** and its jumper", "**Barrette mâle 1 x 2** et son cavalier", "**Stiftleiste 1 x 2** mit Jumper", "**Tira macho 1 x 2** y su puente", "**Strip maschio 1 x 2** con ponticello", "**Mannelijke header 1 x 2** met jumper", "**Listwa 1 x 2** ze zworką", "**Barra macho 1 x 2** e o seu jumper"],
    "jp_n": ["optional: \"ALWAYS ON\", bypasses the power switch", "facultatif : « ALWAYS ON », court-circuite la coupure d'alimentation", "optional: „ALWAYS ON“, überbrückt die Abschaltung", "opcional: «ALWAYS ON», anula el corte de alimentación", "facoltativo: «ALWAYS ON», esclude l'interruzione dell'alimentazione", "optioneel: \"ALWAYS ON\", overbrugt de uitschakeling", "opcjonalnie: „ALWAYS ON”, omija odcinanie zasilania", "opcional: «ALWAYS ON», anula o corte de alimentação"],

    "s_hw": ["Screws", "Visserie", "Schrauben", "Tornillos", "Viti", "Schroeven", "Śruby", "Parafusos"],
    "m3": ["**M3 x 8 self-tapping screw**", "**Vis M3 x 8 autotaraudeuse**", "**Selbstschneidende Schraube M3 x 8**", "**Tornillo autorroscante M3 x 8**", "**Vite autofilettante M3 x 8**", "**Zelftappende schroef M3 x 8**", "**Wkręt samogwintujący M3 x 8**", "**Parafuso autorroscante M3 x 8**"],
    "m3_n": ["6 for the board, 4 for the panel, 2 for the clamp", "6 pour la carte, 4 pour le panneau, 2 pour le pontet", "6 für die Platine, 4 für die Blende, 2 für die Klemme", "6 para la placa, 4 para el panel, 2 para la brida", "6 per la scheda, 4 per il pannello, 2 per il fermo", "6 voor de print, 4 voor het paneel, 2 voor de klem", "6 do płytki, 4 do panelu, 2 do klamry", "6 para a placa, 4 para o painel, 2 para a braçadeira"],
}

# What the board says where the schematic says U1, J2...
PRINTED = {"U1": "TP4056", "U2": "MT3608", "J2": "BATTERY", "J3": "LED STRIP", "J5": "SCREEN", "SW1": "KNOB",
           "JP1": "ALWAYS ON", "J6": "CAMERA BOARD", "J7": "CAMERA BOARD"}

# heading, sentence under it, rows: quantity, part, marks, note, line of the BOM
# (only for the parts without a mark in the BOM: its first words). Two parts and
# two marks in brackets: one or the other, on a single line
S = [
    ("s_mod", None, [
        (1, "cam", "J6 J7", "cam_n", "Freenove"), (1, "oled", "J5", "oled_n", "OLED"), (1, "chg", "U1", "chg_n", "TP4056"),
        (1, "bst", "U2", "bst_n", "MT3608"), (1, "cell", "J2", "cell_n", "LiPo"), (1, "strip", "J3", "strip_n", "White LED")]),
    ("s_res", "res_i", [
        (1, "r100", "R7", None), (3, "r1k", "R9 R14 R15", "r1k_n"), (4, "r10k", "R2 R4 R10 R13", None),
        (4, "r100k", "R1 R3 R8 R12", None), (1, "r200k", "R11", None)]),
    ("s_cap", None, [(3, "c100n", "C5 C6 C7", "c100n_n"), (1, "c100u", "C3", "plus"), (1, "c220u", "C4", "c220u_n")]),
    ("s_dio", None, [
        (4, "d4148", "D4 D5 D7 D8", "d4148_n"), (2, "d5819", "D3 D6", "ring"), (1, "red", "D1", "red_n"),
        (1, "green", "D2", "green_n"), (1, "rgb", "D9", "rgb_n")]),
    ("s_tra", None, [
        (2, ("ndp", "ao"), ("Q1 Q4", "Q6 Q7"), "pmos_n"), (1, "irl", "Q3", "irl_n"), (2, "npn", "Q2 Q5", "npn_n")]),
    ("s_con", None, [
        (1, "ec", "SW1", None), (1, "cap", "SW1", "cap_n", "Knob"), (1, "bz", "BZ1", "bz_n"), (2, "jst", "J2 J3", "jst_n"),
        (1, "h4", "J5", "h4_n"), (2, "h20", "J6 J7", "h20_n"), (1, "pin", "U1 U2", "pin_n", "Male pin"), (1, "jp", "JP1", "jp_n")]),
    ("s_hw", None, [(12, "m3", "", "m3_n", "M3 x 8")]),
]


def check():
    """Same quantities and marks as the BOM, nothing forgotten on either side."""
    bom = list(csv.DictReader(BOM.open()))
    left = {(int(r["Quantity"]), r["Designator"] or r["Part"]) for r in bom}
    for _, _, rows in S:
        for qty, part, marks, _, *module in rows:
            for mark in marks if isinstance(marks, tuple) else (marks,):
                key = next(((q, k) for q, k in left if q == qty and (k.startswith(module[0]) if module else k == mark)), None)
                if not key:
                    raise SystemExit("not in the BOM: %s x %s %s" % (qty, part, mark))
                left.remove(key)
    if left:
        raise SystemExit("missing here: %s" % left)
    for key, texts in T.items():
        if len(texts) not in (1, len(LANGS)):
            raise SystemExit("translations of " + key)


def names(marks):
    printed = dict.fromkeys(PRINTED.get(m, m) for m in marks.split())       # each once, in order
    return " ".join("`%s`" % m for m in printed)


def page(i, lang):
    def t(key):
        return T[key][i if len(T[key]) > 1 else 0]
    links = dict(plan="../../pcb/fabrication/reef_colorimeter_power_plan_1-1.pdf", pcb="../../pcb/README.md",
                 csv="../../pcb/fabrication/reef_colorimeter_power_bom.csv")
    out = ["<!-- made by pcb/parts_list.py: edit the texts there -->", "# " + t("title"), "", t("intro"), "",
           "> " + t("never").format(**links), ""]
    for head, sentence, rows in S:
        out += ["## " + t(head), ""]
        if sentence:
            out += [t(sentence), ""]
        out += ["| %s | %s | %s | %s |" % tuple(t(k) for k in ("qty", "part", "mark", "note")), "|:---:|---|---|---|"]
        for qty, part, marks, note, *_ in rows:
            if isinstance(part, tuple):
                either = "<br>**%s**<br>" % t("or")
                what, where = either.join("%d x %s" % (qty, t(p)) for p in part), either.join(names(m) for m in marks)
            else:
                what, where = t(part), names(marks)
            out.append("| **%d** | %s | %s | %s |" % (qty, what, where, t(note) if note else ""))
        out.append("")
    out += ["## " + t("board"), "", "![%s](../img/power-board-pcb.png)" % t("board"), "", t("sheet").format(**links), "", t("more").format(**links), ""]
    path = ROOT / "doc" / lang / ("parts.md" if lang == "en" else "parts.%s.md" % lang)
    path.write_text("\n".join(out), encoding="utf-8")
    print(path.relative_to(ROOT))


if __name__ == "__main__":
    check()
    for index, code in enumerate(LANGS):
        page(index, code)
