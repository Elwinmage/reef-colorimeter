[← Torna alla pagina principale](README.it.md)

[<img src="https://flagicons.lipis.dev/flags/4x3/gb.svg" width="3%"/>](../en/guide.md) [<img src="https://flagicons.lipis.dev/flags/4x3/fr.svg" width="3%"/>](../fr/guide.fr.md) [<img src="https://flagicons.lipis.dev/flags/4x3/de.svg" width="3%"/>](../de/guide.de.md) [<img src="https://flagicons.lipis.dev/flags/4x3/es.svg" width="3%"/>](../es/guide.es.md) <img src="https://flagicons.lipis.dev/flags/4x3/it.svg" width="3%"/> [<img src="https://flagicons.lipis.dev/flags/4x3/nl.svg" width="3%"/>](../nl/guide.nl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pl.svg" width="3%"/>](../pl/guide.pl.md) [<img src="https://flagicons.lipis.dev/flags/4x3/pt.svg" width="3%"/>](../pt/guide.pt.md)

# Colorimetro da reef: montaggio, configurazione e uso

> Tradotta dalla [guida in inglese](../en/guide.md); in caso di differenza,
> vale quella.

Il colorimetro legge i test colorimetrici dell'acqua (nitrato, nitrito,
iodio…) al posto dell'occhio: la provetta sta in una camera chiusa, sempre
sotto la stessa luce, una fotocamera la fotografa e confronta il suo colore con
la scala del kit, fotografata una volta per tutte.

> **Stato.** Il firmware compila per le due schede e la sua logica è provata
> su computer con una camera simulata, ma **niente ha ancora funzionato su una
> scheda vera**, e nessun pezzo è stato stampato. Vedere *Limiti noti*.

![Montaggio e uso del colorimetro, 2 minuti](../img/video-en.webp)

**Video (2 min, sottotitoli in inglese):** la camera montata pezzo per pezzo,
tre provette lette, poi Home Assistant e il dosaggio assistito. Anche
[con sottotitoli in francese](../img/video-fr.webp).

## 1. Tre modi di usarlo

Lo stesso firmware fa tutti e tre, insieme:

| | Cosa serve | Come |
|---|---|---|
| **Da solo** | uno schermo e da 1 a 3 pulsanti | scegliere il test, avviare i timer e misurare con i pulsanti, leggere il valore sullo schermo |
| **Portatile** | un telefono | l'apparecchio apre il suo Wi-Fi e serve la sua pagina: tutto dal browser, senza Home Assistant, senza rete |
| **Home Assistant** | l'integrazione ESPHome | entità, azioni, card Lovelace; valori registrati in reeftank |

In tutti e tre i casi i valori vanno a Home Assistant appena è raggiungibile;
altrimenti aspettano nell'apparecchio (fino a 50) e partono quando torna, con
la loro data. Senza rete l'apparecchio non ha orologio: la pagina gli dà l'ora
del telefono quando viene aperta, e i valori precedenti vengono datati in base
alla loro età finché l'apparecchio non si riavvia.

## 2. Il montaggio minimo

Ciò che serve per misurare, e nient'altro: la camera stampata, una scheda con
fotocamera e un'illuminazione. Senza schermo né pulsanti, tutto si fa dalla
pagina dell'apparecchio (telefono o computer) o da Home Assistant. Tutto il
resto è un'opzione, da aggiungere quando si vuole (§3). I riferimenti di tutti
i pezzi sono raccolti in §3.10.

| | Cosa serve |
|---|---|
| Scheda | una **Freenove ESP32-S3-WROOM CAM** o una **Seeed XIAO ESP32S3 Sense**, alimentata dal suo cavo USB |
| Luce | 20 cm di **striscia LED COB bianca a 5 V**, CRI 90 o più, da 4000 a 5000 K, larga 8 mm, da tagliare in quattro pezzi da 5 cm; un MOSFET a livello logico per comandarla (IRLZ44N, o un modulo doppio AOD4184); due resistenze, 220 Ω e 10 kΩ |
| Pezzi stampati | la cappa `01`, il cassetto `02`, la piastra della provetta `03`, la piastra di calibrazione di ogni marca di kit (`04` Red Sea, `05` Colombo), il diffusore `06`, il cappello `07`, il supporto della scheda `08` e la sua staffa `12` |
| Minuteria | due quadrati di 20 mm di cartoncino grigio opaco (i testimoni della piastra della provetta), colla, due viti autofilettanti M3 x 8 (la staffa), due pezzi di filamento da 1,75 mm (le spine di centraggio del supporto) |

**Montaggio.** La cappa poggia sul tavolo, il diffusore sopra, il cappello in
cima, con la luce incollata dentro il suo telaio. La scheda va nel suo
supporto, incollato sul coperchio (sotto). Il cassetto entra dal davanti con
una piastra bianca. Stampa, dettagli e misure da adattare:
[`cad/README.md`](../../cad/README.md).

**Il supporto della scheda** (pezzi `08` e `12`, per la scheda Freenove).

![Il supporto della scheda](../img/board-holder.png)

*A sinistra, il supporto sul coperchio; a destra, la scheda al suo posto.
1 ganci dell'antenna, 2 alloggiamento e sede della fotocamera, 3 facce su cui
poggiano lo schermo metallico e i connettori USB, 4 battute anteriori,
5 battute posteriori, 6 colonnine della staffa, 7 spine di centraggio,
8 staffa.*

![Il supporto della scheda, tagliato lungo la scheda](../img/board-holder-section.png)

*Taglio lungo la scheda, antenna a sinistra. 1 gancio, 2 fotocamera sulla sua
sede, 3 obiettivo nel foro del coperchio, 4 schermo metallico del modulo sulla
sua faccia, 5 connettore USB sulla sua faccia, 6 labbro della staffa sul retro
della scheda, 7 spina di centraggio. Il grande rettangolo verde dietro è una
fila di pin.*

La scheda sta **fotocamera in basso, pin in alto**, connettori USB verso il
retro. Lo schermo metallico del suo modulo e i suoi due connettori USB poggiano
su due facce del supporto; le saldature dei pin non toccano nulla. La
fotocamera, libera all'estremità del suo cavo piatto, scende in un
alloggiamento il cui fondo è la sua sede: è questo alloggiamento, non la
scheda, a mettere l'obiettivo sull'asse.

1. **Incollare il supporto.** Il suo contorno è inciso nel coperchio, e due
   fori ciechi da 2 mm coincidono lì con quelli del supporto: infilarci due
   pezzi di filamento da 1,75 mm, lunghi 6 mm, che tengono il supporto in
   posizione mentre la colla fa presa. L'alloggiamento della fotocamera finisce
   sopra il foro del coperchio.
2. **Tenere la scheda inclinata**, l'estremità USB alzata di circa 30 gradi, e
   farla scorrere per il lungo finché l'antenna è sotto i due ganci.
3. **Abbassare la scheda.** La fotocamera entra nel suo alloggiamento dal lato
   dei connettori USB (per questo l'alloggiamento è più lungo di 1,8 mm da quel
   lato) e la scheda si posa tra le sue quattro battute. Se la fotocamera,
   appesa al suo cavo, non entra da sola, guidarla dal lato del supporto, che è
   aperto. La scheda di memoria può restare nel suo slot.
4. **Avvitare la staffa** sulle sue due colonnine, il labbro sul retro della
   scheda, tra le due file di pin: due viti M3 x 8, con delicatezza. Il labbro
   tocca la scheda prima che i piedini tocchino le colonnine: sono le viti a
   tenere la scheda.

Per togliere la scheda: le due viti, la staffa, poi sollevare l'estremità USB;
i fili possono restare collegati. I connettori USB restano liberi sotto la
staffa, e l'intaglio del ripiano permette a un cavo di raggiungere l'uno o
l'altro.

I pulsanti BOOT e RST della scheda, e i suoi LED, finiscono sotto, fuori
portata. Programmare la scheda prima di montarla, oppure tramite il connettore
marcato `USB-UART` sul retro della scheda (leggibile con la scheda al suo
posto), che dovrebbe metterla da solo in modalità di programmazione; gli
aggiornamenti successivi passano dal Wi-Fi.

> **Due misure da verificare prima di stampare.** L'altezza della base
> quadrata della fotocamera (`cam_sq_h`, 2,5 mm, stimata da una foto): la sede
> è 0,3 mm più bassa; con una base più alta la scheda poggerebbe sulla
> fotocamera, con una più bassa la fotocamera avrebbe gioco. E l'altezza dello
> schermo metallico e dei connettori USB sopra la scheda (`comp_h`, 3,2 mm):
> appoggiare la scheda piatta su un tavolo, fotocamera da parte, entrambi
> devono toccarlo insieme.

Lasciata libera, la fotocamera è tenuta dal suo alloggiamento su tre lati e
dallo schermo metallico sopra di lei; verso i connettori USB le restano
1,8 mm. Un pezzo di biadesivo sottile tra lei e lo schermo elimina questo
gioco: incollarlo al primo montaggio, con la fotocamera nel suo alloggiamento,
perché si fissi al posto giusto.

La XIAO non ha ancora un supporto.

**Luce.** Quattro pezzi di striscia da 5 cm, tagliati sui segni, uno al
centro di ciascuna parete interna del telaio del cappello, collegati in
parallelo: i `+` insieme, i `-` insieme. Non serve fare tutto il giro del
telaio: per una striscia da 8 W al metro, quattro pezzi assorbono circa 0,3 A,
tutto il perimetro 0,8 A (guardare la potenza al metro della propria).

Niente LED RGB indirizzabili (WS2812, «NeoPixel») per questa luce. Il loro
bianco è fatto di tre bande strette, rossa, verde e blu: la provetta e la
scala stampata, fatte per somigliarsi sotto una luce bianca continua, non si
confrontano più altrettanto bene. E la loro regolazione d'intensità spezzetta
la luce, lasciando bande sulle foto.

**Cablaggio.**

1. Il `+` dei pezzi a 5 V.
2. Il `-` dei pezzi al drain del MOSFET; il source del MOSFET a GND, la stessa
   GND della scheda.
3. Il gate del MOSFET al pin della luce (GPIO14 sulla Freenove, GPIO1 / D0
   sulla XIAO) tramite la resistenza da 220 Ω, e quella da 10 kΩ tra gate e
   GND: tiene la luce spenta mentre la scheda si avvia.

Anche un modulo relè a 5 V al posto del MOSFET funziona (pacchetto
`light-relay`, §3.5); e la scheda di alimentazione di `pcb/` ha il suo
MOSFET.

Evitare i moduli «IRF520»: quel MOSFET è fatto per 10 V sul gate, con i 3,3 V
della scheda conduce male. Tenere la luce al 100 %: attenuato, un LED
sfarfalla e lascia bande sulle foto.

**Firmware.** Un'immagine pronta (§4), o un YAML di quattro pacchetti:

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

**Cosa si ottiene.** La pagina dell'apparecchio fa tutto: impostazione della
postazione, calibrazione, timer, misura, cronologia (§5 e §6). Home Assistant
riceve i valori, con le sue entità e la sua card Lovelace (§7). Cosa manca
senza opzioni: fare a meno del telefono (schermo e pulsanti), sentire la fine
di un timer (suono), staccarsi dalla presa (batteria).

## 3. Opzioni

Ogni opzione si aggiunge da sola: un pacchetto ESPHome (una riga nel YAML),
qualche filo e, per quelle che si vedono, un pezzo o un'opzione del modello
CAD.

| Opzione | Cosa porta | Componenti | Pacchetto ESPHome | CAD |
|---|---|---|---|---|
| [Interruttore del cassetto](#31-interruttore-del-cassetto-il-cassetto-è-chiuso) | nessuna misura a cassetto aperto; la misura parte quando si chiude | un interruttore reed e un magnete | `sled-switch` | alloggiamenti nella cappa e nel cassetto (`sled_switch`) |
| [Schermo](#33-schermo) | leggere il test e il valore sull'apparecchio | OLED I2C da 0,96", 0,91" o 1,3" | `screen-ssd1306-096`, `screen-ssd1306-091`, `screen-sh1106-130` | ripiano `09` e pannello `10` (`deck_screen`) |
| [Pulsanti](#34-pulsanti) | scegliere il test, avviare i timer e misurare senza telefono | da 1 a 3 pulsanti, o una manopola | `buttons-1`, `buttons-2`, `buttons-3`, `encoder` | pannello `10` (`deck_buttons`) |
| [Batteria](#35-batteria-e-ricarica) | nessuna presa | LiPo 1S, caricatore, elevatore a 5 V | `battery` | vassoio `11` e presa di ricarica (`deck_battery`) |
| [Suono](#36-suono-bip-o-voce) | sentire la fine di un timer | cicalino passivo, o amplificatore I2S e altoparlante | `buzzer`, `speaker`, `voice-fr`, `voice-en` | ripiano `09` (`deck_sound`) |
| [LED di stato](#37-led-di-stato) | lo stato a colpo d'occhio | un LED RGB indirizzabile | `led-rgb` | pannello `10` (`deck_leds`) |
| [Scheda di memoria](#38-scheda-di-memoria) | conservare le foto di calibrazione e le ultime misure | una micro-SD | `sd-card-freenove`, `sd-card-xiao` | |

Le opzioni del modello CAD (`sled_switch`, `deck_...`) si scelgono quando si
esegue lo script che genera i pezzi, vedere
[`cad/README.md`](../../cad/README.md). I file del repository sono quelli dei
valori predefiniti: interruttore del cassetto, schermo da 0,96", tre pulsanti,
un LED, cicalino, batteria.

### 3.1 Interruttore del cassetto: il cassetto è chiuso?

Un interruttore dice se il cassetto è spinto fino in fondo. A cassetto aperto
la misura viene rifiutata; quando si chiude su una provetta che aspettava il
suo timer, la misura parte da sola (impostazione *Misura alla chiusura del
cassetto*: mai, quando una provetta è pronta, ogni volta).

![Interruttore del cassetto](../img/sled-switch.png)

*L'apparecchio visto da dietro e da sotto. 1: l'interruttore reed nel suo
alloggiamento. 2: la scanalatura dei suoi fili. 3: il magnete sotto il fondo
del cassetto.*

**Componenti**: un interruttore reed in vetro da 2 x 14 mm, normalmente
aperto, con sensibilità di 10-15 AT: il pezzo comune è il MKA-14103, venduto
in confezioni; di Littelfuse, il FLEX-14-10-15, con reofori più flessibili. Un
magnete al neodimio a disco da 10 x 2 mm; due fili sottili.

**Montaggio.**

1. Incollare il magnete nell'alloggiamento rotondo sotto il fondo del
   cassetto, sul suo bordo posteriore. Non deve sporgere: il cassetto scorre
   sul tavolo.
2. L'interruttore reed va nell'alloggiamento della parete posteriore della
   cappa. L'alloggiamento è aperto verso l'esterno e chiuso dal lato della
   camera: la parete resta a tenuta di luce. Accorciare i reofori a 3 mm e
   saldare un filo a ciascuno: il vetro va al centro dell'alloggiamento, il
   che lascia quello spazio a ogni estremità. Il filo del reoforo inferiore
   risale sopra il vetro. Non piegare mai un reoforo proprio sul vetro
   (tenerlo con una pinza tra il vetro e la piega): il vetro si incrina.
3. I due fili salgono lungo la scanalatura, sulla cappa poi sul cappello,
   passano sotto la gonna del ripiano e arrivano al coperchio. Del nastro nero
   sopra li tiene.
4. Un filo al pin dell'interruttore, l'altro a GND.

**Prima di incollare**, verificare con un multimetro (continuità) che
l'interruttore si chiuda con il cassetto spinto dentro e si apra appena lo si
tira fuori di uno o due centimetri. Se non si chiude, spingere l'interruttore
reed in fondo al suo alloggiamento, o prendere un magnete più grande
(`mag_d`).

L'interruttore dice che il cassetto è spinto dentro, non che è chiuso al
millimetro: secondo il calcolo si chiude qualche millimetro prima della
battuta. Se resta chiuso troppo a lungo, un interruttore reed meno sensibile
(15-20 AT) riduce questo margine.

**Pin**: per impostazione predefinita il pin del pulsante C (GPIO42 sulla
Freenove, GPIO4 sulla XIAO), quindi al massimo due pulsanti con
l'interruttore. Dargli un altro pin libero con `sled_pin`. Non GPIO0: un
interruttore chiuso all'accensione impedirebbe alla scheda di avviarsi.

**CAD**: `sled_switch` = 1 (predefinito) ricava l'alloggiamento
dell'interruttore reed, la scanalatura e l'alloggiamento del magnete; 0 lascia
cappa e cassetto lisci. Le misure seguono i propri componenti: `reed_l`,
`reed_w`, `reed_depth` per l'interruttore reed, `mag_d`, `mag_t` per il
magnete, `sw_off` per spostare il tutto lungo la parete. Un microinterruttore
va bene anche lui per il firmware, ma non c'è nulla di disegnato per lui.

> La posizione del magnete rispetto all'interruttore reed è calcolata (il
> magnete è 7 mm davanti all'interruttore reed e 3,5 mm sotto il fondo del suo
> alloggiamento), non provata: da qui la verifica con il multimetro. Un
> magnete da 8 x 2 mm è più vicino al limite.

### 3.2 Il ripiano superiore

Lo schermo, i pulsanti, il LED e il suono si montano sul **ripiano** (`09`),
una copertura che poggia sul coperchio sopra l'elettronica, e sul suo
**pannello** (`10`), avvitato sopra. Il ripiano nasconde anche la batteria.
Senza di esso la scheda resta semplicemente nel suo supporto, all'aperto.

![Ripiano superiore, esploso](../img/top-deck-exploded.png)

Niente da incollare: il ripiano è tenuto dalla sua gonna attorno al cappello,
il pannello da quattro viti autofilettanti M3 x 8. Tutto si cabla sul
pannello, in piano sul tavolo, prima di avvitarlo. Sedici pannelli sono pronti
da stampare in `cad/exports/stl/panels/`: ogni schermo (nessuno, 0,96",
0,91", 1,3") con da 0 a 3 pulsanti. Misurare il proprio modulo schermo prima
di stampare: le schede di questi piccoli schermi cambiano da un produttore
all'altro.
Altri quattro hanno la manopola al posto dei pulsanti (`panel_*_knob.stl`).

### 3.3 Schermo

Un piccolo schermo OLED I2C mostra il test selezionato, i timer e il valore.

![Schermo da 0,96"](../img/screen-096.png)

| Modulo | Pacchetto | CAD |
|---|---|---|
| 0,96" 128x64 SSD1306 | `screen-ssd1306-096` | `deck_screen` = 1 |
| 0,91" 128x32 SSD1306 | `screen-ssd1306-091` | `deck_screen` = 2 |
| 1,3" 128x64 SH1106 | `screen-sh1106-130` | `deck_screen` = 3 |

**Cablaggio**: VCC a 3V3, GND, SDA e SCL (GPIO21 / GPIO47 sulla Freenove,
GPIO5 / GPIO6 sulla XIAO).

**CAD**: la scheda dello schermo da 0,96" si avvita sotto la finestra con i
suoi quattro fori (interasse 20 x 22 mm) su quattro colonnine alte quanto il
suo vetro, con viti autofilettanti M2 x 4: il vetro poggia contro il pannello.
Gli altri schermi si inseriscono in una piccola cornice sotto la finestra, due
gocce di colla li tengono.

### 3.4 Pulsanti

Uno, due o tre pulsanti, o una manopola, per fare tutto senza telefono:
scegliere il test, avviare un timer, misurare. Cosa fa ogni pressione è in §6.

**Componenti**: pulsanti collegati tra il loro pin e GND (il pull-up è
interno). Gli switch da tastiera meccanica (tipo Cherry MX) sono una buona
scelta: si incastrano nel pannello e ricevono un tasto. Vanno bene anche i
pulsanti rotondi da pannello da 12 mm (`deck_button_type` = 2). La manopola è
un encoder rotativo con pulsante (EC11, KY-040), al posto dei pulsanti.

**La manopola sul pannello** (`deck_button_type` = 3, il predefinito): la sua
boccola passa in un foro da 7,4 mm e il suo dado la serra da sopra. Sotto, un
anello poco profondo accoglie il suo piccolo dente antirotazione comunque sia
girata (`enc_lug_r`, a 6 mm dall'asse: verificate sulla vostra, o tagliate il
dente e mettete `enc_lug_depth` = 0). Il suo corpo scende 12 mm sotto il
pannello, senza toccare nulla nel ripiano.

![Pannello con lo schermo e la manopola, visto da sotto](../img/panel-knob.png)

*Visto da sotto. 1 colonnine della scheda dello schermo, 2 scheda dello
schermo, 3 manopola, 4 anello del suo dente attorno al foro della boccola.*

**Cablare la manopola.** Un EC11 nudo ha tre pin da un lato e due
dall'altro. Dei tre, quello centrale (C) va a GND e gli altri due (A, B) ai pin
della tabella; i due pin dell'altro lato sono il pulsante, uno a GND e uno al
pin del pulsante A. Nessuna resistenza necessaria, i pull-up sono interni. Su
un modulo KY-040: `CLK` è A, `DT` è B, `SW` il pulsante, `GND` a GND, e `+` a
3,3 V, mai a 5 V (le sue resistenze di pull-up porterebbero 5 V sui pin
dell'ESP32); `+` può anche restare scollegato.

Uno scatto deve spostare di un test. Se uno scatto salta un test o una volta
su due non fa nulla, impostare `encoder_resolution`: `"1"` (predefinito) per
il comune EC11 da 20 scatti e 20 impulsi a giro e per il KY-040, `"2"` per
l'EC11 da 30 scatti e 15 impulsi. Se l'elenco scorre al contrario, scambiare i
fili A e B (o `encoder_a_pin` e `encoder_b_pin`).

| | Freenove | XIAO | Pacchetto |
|---|---|---|---|
| Pulsante A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 / GPIO3 / GPIO4 | `buttons-1`, `buttons-2`, `buttons-3` |
| Manopola A / B (il suo pulsante è il pulsante A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 | `encoder` |

Per una prima prova sulla Freenove senza saldare, scheda sul tavolo:
`button_a_pin: GPIO0` (il pulsante BOOT della scheda) con `buttons-1`. Una
volta la scheda nel suo supporto, questo pulsante è sotto.

Un macro pad USB a tre tasti non si può usare: è una tastiera USB, e il
firmware non ha un host per tastiera USB. Tre switch da tastiera collegati ai
GPIO danno la stessa sensazione.

**CAD**: `deck_buttons` (da 0 a 3) e `deck_button_type`.

### 3.5 Batteria e ricarica

A batteria, l'apparecchio va ovunque. Il pacchetto `battery` dà il livello
della batteria e include il sonno profondo (pacchetto `sleep`): l'apparecchio
si addormenta dopo cinque minuti di inattività (`sleep_after`, modificabile dal
menu, *Settings > Sleep after*, o dalla pagina), quando si sceglie *Power off*
nel menu e quando la batteria è scarica (`battery_empty`, 3,35 V). Il pulsante
A (la pressione della manopola) lo risveglia, quindi serve almeno un pulsante o
la manopola, su un pin RTC (da GPIO0 a GPIO21). Da solo non si addormenta mai
durante una misura, un timer, una fiala in attesa, una domanda sullo schermo o
con il menu aperto. *Power off* lo addormenta comunque, dopo conferma: i timer
in corso vanno persi, come a ogni riavvio. Il pacchetto `sleep` da solo dà il
sonno profondo senza il livello della batteria.

Addormentato, l'ESP32-S3 consuma una decina di µA e lo schermo è spento, ma ciò
che resta alimentato continua a consumare: il LED di alimentazione della
scheda, quello di un modulo relè, l'elevatore, il regolatore dello schermo
(qualche mA in tutto). Per un apparecchio riposto per settimane, staccate la
batteria con un interruttore.

![Sotto il ripiano](../img/top-deck-inside.png)

*Il ripiano aperto: la batteria nel suo vassoio, il caricatore dietro, la sua
presa USB-C nella parete posteriore, l'elevatore davanti alla scheda della
fotocamera, il relè a destra.*

**La batteria**: una LiPo piatta a una cella (3,7 V). Il vassoio è fatto per
una 103450 (52 x 35 x 10 mm, circa 2000 mAh); `batt_l` e `batt_w` lo adattano
a un'altra.

**Con la scheda Freenove**, che non ha caricatore, servono due moduli:

- un **caricatore TP4056 USB-C, con protezione** (28 x 17,5 mm);
- un **elevatore a 5 V**: un MT3608, o un elevatore con uscita fissa a 5 V da
  almeno 1 A.

Cablaggio:

1. la batteria su `B+` e `B-` del caricatore;
2. `OUT+` e `OUT-` del caricatore sull'ingresso dell'elevatore;
3. l'uscita dell'elevatore su `5V` e `GND` della scheda, e sulla striscia LED;
4. per il livello: due resistenze da 100 kΩ in serie tra `B+` e GND, il loro
   punto centrale su GPIO2.

> **Regolare l'MT3608 prima di collegare la scheda.** La sua uscita è
> regolabile e può arrivare a 28 V: girare la sua vite con un multimetro
> sull'uscita finché legge da 5,0 a 5,1 V, e solo allora collegare. Un
> elevatore a uscita fissa non ha bisogno di regolazione.

Da evitare: i moduli «power bank» con il chip IP5306. Tagliano l'uscita
quando si assorbono meno di 50 mA per una trentina di secondi: in
sospensione, l'apparecchio perderebbe l'alimentazione e il pulsante A non lo
risveglierebbe più.

**Dove va ogni cosa.** Con la Freenove, ogni modulo ha il suo pezzo incollato
sul coperchio, dentro un contorno inciso, e una canalina li collega
(`deck_power` = 1, il predefinito):

![L'alimentazione sul coperchio, vista dall'alto](../img/power-layout.png)

*Visto dall'alto, senza ripiano. 1 presa USB-C (quella del caricatore),
2 caricatore, 3 batteria, 4 elevatore, 5 relè della luce, 6 canalina, 7 foro
dei fili della striscia LED, 8 scheda della fotocamera. Arancione: lato
batteria (3,7 V); rosso: 5 V; giallo: striscia LED; blu tratteggiato: comando
del relè. Ogni colore è una coppia di fili (`+` e GND), tranne il comando.*

![Lo stesso in prospettiva](../img/power-modules.png)

- **Presa USB-C**: quella del caricatore stesso. Sporge un poco dalla faccia
  posteriore del cappello, in una tacca del ripiano aperta in basso: il
  ripiano si toglie senza toccarla. Tutto si alimenta e si ricarica da lì.
  (`usbc_panel` = 1 rimette una presa da pannello in un pezzo suo, `13`,
  cablata su `IN+` / `IN-` del caricatore.)
- **Caricatore**: nel suo alloggio dietro la batteria, presa verso il retro.
- **Elevatore MT3608** (`14`, 30 x 17,5 mm): in una cornice davanti alla
  scheda della fotocamera, sotto il pannello. Il suo ingresso (`VIN`, il lato
  della sua presa USB-C, che resta inutilizzata) a sinistra, verso il
  caricatore; l'uscita a destra; il trimmer verso il retro.
- **Relè** (`15`): a destra della scheda della fotocamera, pin `S + -` in
  avanti, morsettiera a vite indietro. Per una scheda con un foro in ogni
  angolo (relè JQC3F, `relay_holes` = 4): quattro colonnine con un perno in
  ogni foro; una goccia di colla a caldo la tiene per sempre. Le sue misure
  vengono da una foto (26 x 34 mm, fori a 3 mm dai bordi): **misurate la
  scheda** prima di stampare il pezzo `15` (`relay_w`, `relay_l`,
  `relay_hole_edge`). La scheda stretta con optoisolatore e due fori è
  `relay_holes` = 2.
- **Canalina** (`16`): un solo pezzo, da dietro la batteria all'elevatore e
  poi al relè. Delle linguette trattengono i fili; escono sopra la parete
  dove serve.
- **Fili della striscia LED**: salgono da un foro di 6 mm nel coperchio,
  subito dietro la morsettiera del relè (`led_cable` = 1), invece di uscire dal
  retro del cappello.
- **Cicalino**: nel suo anello sotto il ripiano, a 20 mm dal bordo destro:
  resta 3 mm sopra il relè.

**Cablaggio** (i colori del disegno):

1. niente da cablare per l'USB: la presa del caricatore è quella
   dell'apparecchio;
2. batteria su `B+` / `B-`;
3. `OUT+` / `OUT-` del caricatore su `VIN+` / `VIN-` dell'elevatore, nella
   canalina;
4. `OUT+` / `OUT-` dell'elevatore (regolato a 5,0-5,1 V prima di collegare
   qualsiasi cosa) su `5V` e `GND` della scheda, nella canalina (questi due pin
   sono in fondo alla fila di sinistra, lato USB); e su `+` / `-` del relè, e
   sul suo contatto `COM`;
5. contatto `NO` del relè sul `+` della striscia; il `-` della striscia a GND;
6. `S` del relè sul pin della luce (GPIO14 sulla Freenove);
7. partitore della batteria su GPIO2, come sopra.

> **Con una presa da pannello** (`usbc_panel` = 1), se non succede nulla con
> un caricatore USB-C e un cavo C-C, alla presa mancano le resistenze che
> annunciano un apparecchio al caricatore: usate un cavo A-C, che funziona
> sempre.

**Relè al posto del MOSFET.** Un relè fa solo acceso e spento, e scatta a ogni
foto; la sua bobina assorbe circa 70 mA mentre la luce è accesa. Nel YAML, il
pacchetto `light-relay` sostituisce `light`. La maggior parte di questi moduli
si attiva quando l'ingresso è alto; se il proprio si attiva con l'ingresso
basso, impostare `light_relay_inverted: "true"` e verificare che si rilasci
con il pin a 3,3 V: alcuni moduli a 5 V restano attivi, e allora serve un
transistor.

**Un cicalino da 12 x 8,5 mm** è molto probabilmente un cicalino magnetico
passivo «12085» da 16 ohm: serve un transistor (un S8050 o un 2N2222, 1 kohm
sulla base, un diodo 1N4148 in parallelo al cicalino), non il pin
direttamente.

**La scheda principale** (`deck_power` = 2) riunisce tutto su un'unica scheda
di 100 x 100 mm, in [`pcb/`](../../pcb/README.md): caricatore, elevatore,
interruzione dell'alimentazione (consumo quasi nullo da spenta), luce,
cicalino, e anche lo schermo e la manopola, proprio sotto il pannello. Tutto si
salda con il saldatore; il caricatore e l'elevatore restano i moduli USB-C
TP4056 e MT3608, saldati su pin. La scheda della fotocamera si innesta da
sotto, e l'insieme si avvita su sei colonnine (`17`). Si cablano solo la
batteria e la striscia LED, ciascuna sul suo connettore. Regolare l'elevatore a
5,2 V prima di saldarlo e verificare la polarità del connettore della batteria.

[**Elenco dei componenti**](parts.it.md)

![La scheda principale nella scatola](../img/power-board-case.png)

Firmware: `main-board` sostituisce `battery`, `sleep`, `power-latch` e `light`
(toglierli, insieme a `light-relay`). Il livello della batteria appare in alto a
destra sullo schermo, in *Settings > System*, in Home Assistant e sulla card; con
`led-rgb`, il LED lo indica all'avvio (verde, arancione, rosso, bianco su USB) e
poi lampeggia in rosso quando è quasi scarica. È una stima. Stampare `09`, `10`, `11` e `17` da
`cad/exports/power-board/`; un cappello già stampato può restare, cambiano solo
i suoi segni incisi. I file Gerber e l'elenco dei componenti sono pronti, ma
nessuna scheda è ancora stata prodotta: vedere
[`pcb/README.md`](../../pcb/README.md).

**Con la XIAO**, nessun modulo: la scheda ha il suo caricatore. La batteria si
salda sulle piazzole `BAT+` e `BAT-` sotto la scheda e si ricarica dalla presa
USB-C della scheda, lentamente (circa 100 mA: una ventina d'ore per 2000 mAh,
basta una batteria da 500 a 1000 mAh). Ma a batteria la XIAO non dà più i
5 V: la luce ha bisogno del suo elevatore a 5 V, tra `BAT+` e il `+` della
striscia (regolato prima, come sopra). Il partitore serve ancora per il
livello, su GPIO9 (D10); con la scheda di memoria quel pin è occupato:
indicarne un altro con `battery_pin`.

Senza partitore il livello mostrato non vuol dire nulla, ma la sospensione
funziona.

**CAD**: `deck_battery` = 1 (predefinito) dà il vassoio della batteria,
l'alloggiamento della scheda del caricatore (`chg_board_l`, `chg_board_w`) e
l'intaglio della sua presa nel retro del ripiano; 2 dà solo il vassoio, per la
XIAO; 0 niente. Il vassoio (`11`) si incolla sul coperchio, dentro il suo
contorno inciso. La scheda del caricatore scorre dietro la batteria, presa
verso il retro; i fili della batteria passano dalla fessura della parete tra
le due, i fili verso la scheda sopra la parete destra dell'alloggiamento,
abbassata lì. L'elevatore si fissa accanto con biadesivo. Non c'è un
interruttore generale.

### 3.6 Suono: bip o voce

- **Cicalino passivo** (piezo senza oscillatore), pacchetto `buzzer`: suona
  alla fine di un timer, per i promemoria e a ogni risultato. GPIO3 sulla
  Freenove, GPIO43 (D6) sulla XIAO.
- **Altoparlante**, pacchetto `speaker`, al posto del cicalino: un
  amplificatore I2S MAX98357A e un piccolo altoparlante (4 o 8 ohm, 28 mm).
  L'apparecchio diventa un lettore multimediale di Home Assistant, che può
  fargli dire «Lo iodio è pronto per la misura» (§7).
- **Voce senza Home Assistant**, pacchetti `voice-fr` e `voice-en`: lo stesso
  altoparlante, con frasi conservate nel firmware.

Cicalino o altoparlante: l'uno o l'altro. Sulla Freenove l'amplificatore usa i
pin dello slot della scheda di memoria: altoparlante **o** scheda.

**CAD**: `deck_sound` = 1 (cicalino da 12 mm) o 2 (altoparlante da 28 mm): un
anello sotto il piano superiore del ripiano, dietro dei fori.

### 3.7 LED di stato

Un LED RGB indirizzabile indica lo stato da lontano (i colori sono in §6),
pacchetto `led-rgb`. La Freenove ne ha uno sulla scheda (GPIO48), ma è
nascosto sotto il ripiano: per vederlo, cablarne uno nel foro del pannello.
Sulla XIAO: GPIO44 (D7).

Il foro del pannello è largo 5,2 mm (`led_d`): è fatto per un LED
indirizzabile **a foro passante da 5 mm** (PL9823, APA106), infilato da sotto.
Va bene anche un pixel WS2812B sulla sua piccola schedina rotonda (circa
10 mm), incollato sotto il foro. Una barretta da 8 LED (51 x 10 mm) è troppo
lunga per il pannello predefinito: restano 22 mm tra lo schermo e il terzo
pulsante.

**Cablaggio**: 5 V, GND, e l'ingresso dati (DIN) sul pin.

**Ordine dei colori**: `rgb_led_order: RGB` per un LED a foro passante da
5 mm; `GRB`, il predefinito, per un WS2812. Con l'ordine sbagliato rosso e
verde sono scambiati: un risultato `ok` si accenderebbe di rosso.

**CAD**: `deck_leds` = 0, 1 o 3 fori.

### 3.8 Scheda di memoria

Con una micro-SD (FAT32) l'apparecchio conserva le foto di ogni calibrazione e
le ultime misure di ogni test (§6). Sulla Freenove va nello slot della scheda
(pacchetto `sd-card-freenove`); sulla XIAO, nello slot della scheda di
espansione Sense (pacchetto `sd-card-xiao`).

### 3.9 Pin, e cosa non va insieme

Pin predefiniti; ognuno si cambia con una sostituzione (`light_pin`,
`button_a_pin`, `sled_pin`, `battery_pin`…), vedere §4.

| Funzione | Freenove S3 CAM | XIAO S3 Sense |
|---|---|---|
| Luce | GPIO14 | GPIO1 (D0) |
| Schermo SDA / SCL | GPIO21 / GPIO47 | GPIO5 (D4) / GPIO6 (D5) |
| Pulsante A / B / C | GPIO1 / GPIO41 / GPIO42 | GPIO2 (D1) / GPIO3 (D2) / GPIO4 (D3) |
| Manopola A / B (il suo pulsante è il pulsante A) | GPIO41 / GPIO42 | GPIO3 / GPIO4 |
| Interruttore del cassetto | GPIO42 (il pin del pulsante C) | GPIO4 (il pin del pulsante C) |
| Cicalino | GPIO3 | GPIO43 (D6) |
| LED RGB | GPIO48 (sulla scheda) | GPIO44 (D7) |
| Misura della batteria | GPIO2 | GPIO9 (D10) |
| Amplificatore I2S LRCLK / BCLK / DIN | GPIO38 / GPIO39 / GPIO40 | GPIO8 / GPIO7 / GPIO43 |
| Scheda di memoria | slot della scheda: GPIO38 / 39 / 40 | scheda di espansione: GPIO7 / 8 / 9 / 21 |

Cosa non va insieme:

- l'interruttore del cassetto e un terzo pulsante (stesso pin), a meno che
  l'interruttore non abbia un altro pin;
- interruttore del cassetto e manopola: il contatto B della manopola è su quel
  pin. Dare un altro pin all'interruttore del cassetto con `sled_pin`, per
  esempio il pin della misura della batteria quando il livello non viene
  misurato (GPIO2 sulla Freenove; GPIO9 sulla XIAO, che la scheda di memoria
  occupa anche lei);
- cicalino e altoparlante;
- sulla Freenove, altoparlante e scheda di memoria (stessi pin);
- sulla XIAO la scheda di memoria occupa da D8 a D10: niente altoparlante né
  misura della batteria su quei pin.

ESPHome avverte che GPIO3 (il cicalino della Freenove) è un pin di strapping:
innocuo per un'uscita che a riposo è bassa.

### 3.10 Elenco dei componenti, con riferimenti

Per la scheda principale (`deck_power` = 2), vedere il suo elenco: [**Elenco dei componenti**](parts.it.md).

Riferimenti annotati a dicembre 2026. I componenti senza marca (schermi,
moduli caricatore, strisce) cambiano da un venditore all'altro: verificarne le
misure prima di stampare. Nessuno è ancora stato provato con l'apparecchio.

**Montaggio minimo**

| Componente | Riferimento | Q.tà | Note |
|---|---|---|---|
| Scheda con fotocamera | Freenove ESP32-S3-WROOM CAM, rif. **FNK0085**; o Seeed Studio XIAO ESP32S3 Sense, rif. **113991115** | 1 | Va bene anche la variante da 16 MB della Freenove (FNK0085B). La XIAO Sense arriva con la sua fotocamera e la scheda micro-SD; il suo sensore è un OV2640 o un OV3660 a seconda del lotto |
| Striscia LED | striscia COB («FCOB») bianca a **5 V**, 320 LED/m, CRI 90 o più, 4000 K, larga 8 mm; per esempio SuperLightingLED FSLDRCOB-5V | 20 cm | quattro pezzi da 5 cm |
| MOSFET | **IRLZ44N** (contenitore TO-220); o un modulo pronto da cablare «dual AOD4184» (34 x 17 mm), comandato a 3,3 V | 1 | nessun modulo IRF520 |
| Resistenze | 220 Ω e 10 kΩ, 1/4 W | 1 + 1 | con l'IRLZ44N |
| Testimoni grigi | cartoncino grigio neutro 18 % (cartoncino grigio da fotografo) | 2 quadrati da 20 mm | |
| Filamento | nero opaco per la cappa, il cassetto e il cappello; bianco opaco per le piastre; naturale o bianco per il diffusore da 0,8 mm | | PLA o PETG |
| Alimentazione | caricatore USB a 5 V, 1 A o più, e il suo cavo USB-C | 1 | |
| Supporto della scheda | viti autofilettanti M3 x 8; filamento da 1,75 mm | 2 viti, 2 pezzi da 6 mm | la staffa della scheda Freenove; le spine di centraggio del supporto |

**Opzioni**

| Opzione | Componente | Riferimento | Q.tà |
|---|---|---|---|
| Interruttore del cassetto | interruttore reed | **MKA-14103**, classe 10-15 AT; o Littelfuse **FLEX-14-10-15** (RS 905-8871) | 1 |
| | magnete | neodimio N35, disco da 10 x 2 mm | 1 |
| Ripiano superiore | viti del pannello | M3 x 8 autofilettanti | 4 |
| Schermo | modulo OLED I2C a 4 pin | 0,96" SSD1306 128x64; o 0,91" SSD1306 128x32; o 1,3" SH1106 128x64 | 1 |
| Pulsanti | switch da tastiera | Cherry MX o compatibili (Gateron, Kailh), montaggio su piastra, con i loro tasti | da 1 a 3 |
| | o pulsanti rotondi | **PBS-33B** (foro da 12 mm) | da 1 a 3 |
| | o manopola | encoder EC11, o modulo KY-040 (con il suo dado sul pannello, `deck_button_type` = 3) | 1 |
| Batteria | batteria | LiPo **103450**, 3,7 V, 2000 mAh, con circuito di protezione; per esempio Jauch LP103450JH+PCM+PTC | 1 |
| | caricatore (Freenove) | **modulo TP4056 USB-C con protezione** (chip TC4056A e DW01A), 28 x 17,5 mm: la sua presa è quella dell'apparecchio | 1 |
| | elevatore a 5 V | modulo **MT3608** con ingresso USB-C, 30 x 17,5 mm (da regolare), o elevatore a 5 V fisso da 1 A o più | 1 |
| | presa da pannello | **presa USB-C femmina a scatto, 2 fili** (foro 13,5 x 5,45 mm, flangia 17,7 x 9,4 mm) (solo con `usbc_panel` = 1) | 1 |
| | al posto del MOSFET | **scheda relè 5 V, 1 canale**, con un foro in ogni angolo (relè JQC3F-05VDC-C, pin S + -); o quella stretta con optoisolatore (SRD-05VDC-SL-C, 35,2 x 16,2 mm, pin V G T, `relay_holes` = 2) | 1 |
| | partitore | resistenze da 100 kΩ | 2 |
| Suono | cicalino | TDK **PS1240P02BT**: piezo passivo da 12,2 x 6,5 mm, collegato direttamente al pin | 1 |
| | o cicalino «12085» | cicalino magnetico passivo da 12 x 8,5 mm, con transistor S8050 o 2N2222, 1 kΩ e diodo 1N4148 | 1 |
| | o amplificatore e altoparlante | amplificatore I2S **MAX98357A** (Adafruit 3006) e altoparlante da 28 mm, 8 Ω, 2 W | 1 + 1 |
| LED di stato | LED indirizzabile da 5 mm | **PL9823-F5** o **APA106-F5** (con `rgb_led_order: RGB`) | 1 |
| Scheda di memoria | micro-SD | al massimo 32 GB, formattata in FAT32 | 1 |

Due trappole: i cicalini elettromagnetici passivi da 16 Ω (spesso marcati
«12085») assorbono troppo per un pin, serve un transistor; e non si deve usare
una batteria senza circuito di protezione.

## 4. Installare il firmware

**Immagine pronta.** Le release contengono quattro immagini
(`freenove-oled096`, `freenove-oled091`, `xiao-oled096`, `xiao-oled091`),
ognuna con schermo, tre pulsanti e cicalino (più il LED di stato e la scheda
di memoria sulla Freenove). Ciò che non è cablato viene ignorato.

1. Collegare la scheda in USB, aprire <https://web.esphome.io> (Chrome o
   Edge), *Connect*, *Install*, scegliere
   `reef-colorimeter-<image>.factory.bin`.
2. Dargli il proprio Wi-Fi da quella pagina, o saltare: l'apparecchio apre
   allora il suo hotspot `reef-colorimeter-xxxxxx` e la sua pagina è su
   <http://192.168.4.1>.
3. Home Assistant lo rileva; la dashboard ESPHome propone di *adottarlo* e
   scrive il YAML qui sotto.

**Il proprio YAML.** Copiare [`esphome/reef-colorimeter.yaml`](../../esphome/reef-colorimeter.yaml)
e tenere le righe di ciò che si è cablato. I pacchetti delle opzioni sono
descritti in §3. Ognuno è un breve file commentato di `esphome/packages/`:
aprirne uno per vedere cosa fa l'opzione e per modificarla (melodie, durate
delle pressioni, colori del LED…).

## 5. Prima configurazione

Aprire la pagina dell'apparecchio: `http://<il suo indirizzo>/`.

**Postazione** (una volta). Mettere la piastra bianca della provetta nella
camera. Scattare una foto, poi posizionarvi sopra il cerchio della provetta,
la zona bianca e le pastiglie di riferimento (i testimoni grigi). Il pulsante
dell'esposizione cerca l'impostazione della fotocamera che porta la zona bianca
al livello giusto e la blocca per tutte le foto successive. Salvare.
*Clear the exposure* la dimentica, per ricominciare.

**Calibrazione** (una volta per test; di nuovo circa una volta all'anno, o
quando la luce è cambiata). Scegliere il test, inserire la piastra di
calibrazione con la scheda del kit e fotografarla; posizionare il riquadro
sulla scheda (i campioni sono piazzati secondo il catalogo, correggere se
serve) e leggere i colori; rimettere la piastra della provetta **vuota** e
fotografarla. Facoltativo: provette di valore noto sostituiscono la scheda
stampata.

**Impostazioni.** L'acquario reeftank, l'invio automatico, i tempi di
reazione, i promemoria, i suoni. I pulsanti e il piccolo schermo vi sono
riprodotti, per provarli prima di cablare.

## 6. Uso quotidiano

### Timer di reazione

Ogni test ha il suo tempo di attesa tra l'ultimo reagente e la lettura (dal
catalogo; inserire il proprio in *Impostazioni*). Avviare il timer di un test
quando si aggiunge il suo ultimo reagente. Ne corrono diversi insieme:

> Preparo lo iodio (20 min) e avvio il suo timer. Un minuto dopo preparo il
> nitrato (9 min) e avvio il suo timer. A 10 min l'apparecchio suona: **NO3
> pronto**. Va per primo nella camera. A 20 min: **I pronto**.

Quando una reazione è finita l'apparecchio suona, il LED pulsa giallo, lo
schermo e la card mostrano il test e lo selezionano. Se resta non letto, lo
ricorda ogni minuto (cinque volte per impostazione predefinita).

![Timer](../img/page-timers.png)

### Misura e riconoscimento del test

Scegliere il test, o lasciare **AUTO**: la provetta viene letta su ogni scala
calibrata e l'apparecchio tiene i test a cui il suo colore corrisponde.

- Un solo test possibile (l'arancione dello iodio): quello.
- Più test della stessa tinta (un viola chiaro è nitrito **o** nitrato): se
  solo la provetta di uno di essi aspettava il suo timer, è quello.
  Altrimenti l'apparecchio **chiede**: elenca i test possibili con il valore
  che darebbe ciascuno.
- Nessuna scala corrisponde: la più vicina viene segnalata come errore e non
  si invia nulla.

Ogni risultato è `ok`, `warning` o `error`; per impostazione predefinita si
invia solo `ok`.

### Tre protezioni

- **Camera vuota.** A ogni calibrazione l'apparecchio ricorda com'è la piastra
  senza provetta. Una misura che trova la stessa cosa risponde «nessuna
  provetta» invece di un valore (impostazione *Camera vuota*, 0 per
  disattivarla).
- **Reazione finita?** Con *Rileggere dopo* (30 s per esempio) il colore viene
  letto una seconda volta: il valore è la seconda lettura, e un colore che si è
  spostato nel frattempo trasforma il risultato in `warning` («il colore sta
  ancora cambiando»), non inviato. Disattivato per impostazione predefinita:
  allunga altrettanto la misura.
- **Interruttore del cassetto** (opzione di §3.1). Nessuna misura a cassetto
  aperto. Quando si chiude su una provetta che aspettava il suo timer, la
  misura parte da sola (*Misura alla chiusura del cassetto*: mai, quando una
  provetta è pronta, ogni volta).

### Scheda di memoria

Con una micro-SD (opzione di §3.8) l'apparecchio vi conserva le foto di **ogni
calibrazione** (la scheda del kit, la piastra vuota) con il suo file, e le
**ultime misure di ogni test** (20 per impostazione predefinita) con la loro
foto e tutto il dettaglio della lettura. Vederle nella scheda *Debug* della
pagina, o leggere la scheda su un computer
(`reef-colorimeter/measurements/<test>/`, `.../calibrations/<test>/`). Senza
scheda non cambia nulla: la flash conserva ciò che serve all'apparecchio, e le
ultime 10 misure di tutti i test.

### Schermo e pulsanti

| | 1 pulsante | 2 pulsanti | 3 pulsanti | manopola |
|---|---|---|---|---|
| Test successivo | pressione breve | A breve | A breve | girare |
| Test precedente | | | A lunga | girare |
| Misurare / confermare | pressione lunga (0,7 s) | B breve | B breve | premere |
| Avviare / fermare il timer del test mostrato | doppia pressione | B lunga | C | pressione lunga |
| Indietro (abbandonare una domanda, scartare una provetta pronta, tornare ad AUTO) | 3 s | A lunga | B lunga | 3 s |

**Dopo un risultato**, una volta che Home Assistant ha risposto (un secondo o
due, vedere
[Registrazione dei valori, dosaggio assistito](#registrazione-dei-valori-dosaggio-assistito)),
lo schermo aggiunge la tendenza rispetto al valore precedente: `ppb -10 (60)`
si legge «10 in meno dei 60 dell'ultima volta». Quando una pompa dosatrice
propone un'altra dose, la riga in basso dice `OK: dose 2.1>2.5`. **OK** apre
allora la domanda (la pompa, la dose che prenderebbe); **di nuovo OK la
applica**. Qualunque altro pulsante, o due minuti senza risposta, lascia la
pompa com'è: la proposta resta in sospeso in Home Assistant. Senza nulla a cui
rispondere (`dose 2.1 confirmed`, `suspect: test again`, o nessuna pompa su
quel parametro), qualunque pulsante conferma la lettura del risultato come
prima.

LED di stato: spento, niente da fare; blu, misura in corso; giallo pulsante,
una provetta è pronta; viola pulsante, una domanda: quale test? o applicare
questa dose?; verde, arancione, rosso: risultato `ok`, `warning`, `error`.

![Successione delle schermate](../img/screen-flow.svg)

*La successione delle schermate (con la manopola; per i pulsanti, vedere la tabella sopra).*

### Il menu

L'elenco dei test termina con **MENU**; **OK** lo apre. Nel menu:

| | 1 pulsante | 2 pulsanti | 3 pulsanti | manopola |
|---|---|---|---|---|
| Riga successiva / precedente | pressione breve | A breve | A breve / A lungo | girare |
| Aprire, eseguire | pressione lunga (0,7 s) | B breve | B breve | premere |
| Risalire di un livello | doppia pressione | B lungo | C | pressione lunga |
| Uscire dal menu | 3 s | A lungo | B lungo | 3 s |

Si chiude da solo dopo un minuto senza pulsanti.

Con la manopola gli elenchi si fermano alla prima e all'ultima riga; con i
pulsanti ricominciano.

![Mappa del menu](../img/menu-map.svg)

*Le pagine del menu. In verde: agisce ed esce dal menu. In arancione: agisce e resta. In grigio: solo visualizzazione. `*`: con il pacchetto `sleep` o `battery`. `< Back` risale di un livello.*

![Pagine del menu](../img/screen-menu.png)

```
MENU vX.Y.Z
├─ Measure        Auto, poi i test (raggruppati per marca oltre 5)
├─ Timers         in corso (OK = annullare), Start... per avviarne uno
├─ Results        Send waiting · Dose to confirm · Last values
├─ Settings
│  ├─ My tests     [x] / [ ]
│  ├─ Calibration  età della calibrazione, ! dopo un anno
│  ├─ Sound        On / Off
│  ├─ Sleep after  Never, 1-30 min, 1 h   (sleep / battery)
│  ├─ Network      IP, Wi-Fi, Home Assistant
│  └─ System       versione, Restart
└─ Power off      sonno profondo, dopo conferma (sleep / battery)
```

*My tests* toglie un test dai pulsanti e dal menu senza toccarne la
calibrazione; anche la pagina lo regola (*Settings*, colonna
*On the device*). *Results > Send waiting* invia subito i valori che
aspettano Home Assistant, *Dose to confirm* riapre la domanda della pompa. Una
calibrazione posiziona i campioni su una foto: il menu indica solo l'indirizzo
della pagina. *Sleep after* e *Power off* compaiono solo con il pacchetto
`sleep` o `battery`. I testi dello schermo sono in inglese.

## 7. Home Assistant

**Entità**: ultimo valore, ultimo risultato, stato, timer di reazione, valori
in attesa, pulsante *Misura*, fotocamera della camera, luce della camera (più
LED, batteria, voce, aggiornamento del firmware con le loro opzioni).

Con il pacchetto `sleep` o `battery`, il pulsante *Power off* mette subito il
dispositivo a riposo, senza conferma: i timer in corso vanno persi. Non fa
nulla durante una misura. A riposo il dispositivo non è in rete: solo il
pulsante A (la pressione della manopola) lo risveglia, non Home Assistant.

Ci sono anche due impostazioni del pacchetto `sleep`: *Automatic sleep* (spento:
il dispositivo va a riposo solo su richiesta) e *Sleep after*, da 1 a 120 minuti
senza attività. Seguono il menu e la pagina.

Il sensore *Status* passa a `sleeping` subito prima del riposo e conserva questo
valore fino al risveglio; un dispositivo che sparisce senza addormentarsi
(corrente assente) diventa *non disponibile*.

**Azioni** (`esphome.<nome>_...`): `measure` (test: un id, `auto`, o vuoto per
il test selezionato), `timer_start` (test, seconds: 0 = il tempo del test),
`timer_cancel`, `choose`, `discard`, `send_waiting`, `power_off`, `dose_answer` (advice:
l'id di una dose proposta come la dà `get_state`; apply: true per impostarla
sulla pompa, false per lasciarla in sospeso), `get_state`.

**Eventi**: `esphome.reef_colorimeter_measurement` (test, parameter, value,
unit, status, time) e `esphome.reef_colorimeter_timer` (event: started /
finished / reminder, test, label, name).

### Card Lovelace

![Card](../img/card-timers.png)

Questo pulsante apre la card nel **Marketplace** del vostro Home Assistant; poi
*Installa*, e ricaricare la pagina:

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

Prima di Home Assistant 2026.11, lo stesso pulsante apre HACS. La card è un
repository personalizzato: serve un account GitHub collegato al Marketplace.

A mano: copiare `dist/reef-colorimeter-card.js` in `config/www/`, aggiungere
`/local/reef-colorimeter-card.js` come risorsa della dashboard (modulo
JavaScript).

La card trova da sola i colorimetri di Home Assistant: il nome, la pagina e il
sensore di stato. Se sono più di uno, mostra un elenco; per fissarla su uno di
essi, sceglierlo nell'editor della card, oppure in YAML:

```yaml
type: custom:reef-colorimeter-card
device: reef_colorimeter   # facoltativo
```

Mostra i timer, avvia la misura, chiede quando due test hanno lo stesso
colore, e mostra l'ultimo risultato con la sua tendenza e la dose che una
pompa ne ricava (*Applica* / *Non ora*, vedere sotto).

Il pulsante ⏻, in alto, mette il dispositivo a riposo dopo conferma (pacchetto
`sleep` o `battery`).

**Postazione e calibrazione dalla card.** Il pulsante ◎ apre queste due
schermate della pagina in una finestra. Passano per Home Assistant: funziona in
HTTPS e fuori casa, senza chiedere la password della pagina.

![La dose proposta, sulla card](../img/card-dose.png)

### Registrazione dei valori, dosaggio assistito

Ogni valore viene registrato con `reeftank.water_test` (acquario, parametro,
valore, data della misura): indicare l'acquario nel YAML (`aquarium:`) o nelle
*Impostazioni*. Il sensore di chimica di reeftank è dove le altre integrazioni
leggono l'ultimo test.

**La risposta torna all'apparecchio.** Nella stessa chiamata, reeftank dice
come il valore si confronta con il precedente, e chiede alle pompe dosatrici di
quell'acquario cosa ne ricavano: una testa ReefDose (integrazione redsea) o un
canale Reefdoser EVO (integrazione aquamedic), o una testa Chihiros (integrazione reeftank), in **dosaggio assistito** su
quel parametro ricalcola la sua dose con il nuovo valore. Schermo, pagina e
card Lovelace mostrano allora:

- la **tendenza**: di quanto si è spostato il valore, in su o in giù, e da
  quale valore (con la sua data sulla pagina);
- per ogni pompa, la sua **dose attuale e quella che propone** (per esempio
  2,1 → 2,5 mL al giorno), con una nota quando la variazione è stata limitata
  dal limite proprio della pompa (20 % per impostazione predefinita);
- oppure **dose confermata** quando la dose attuale è quella giusta, o
  **ripetere il test** quando il valore non corrisponde a ciò che prevede lo
  storico della pompa: nessuna dose viene proposta su un valore dubbio.

![La dose proposta, sulla pagina](../img/page-dose.png)

**Sì o no.** Nulla viene cambiato su una pompa senza la propria risposta:

- **sì** (*Applica* sulla pagina o sulla card, OK due volte
  sull'apparecchio): la dose viene impostata sulla pompa tramite
  `reeftank.dose_apply`, e l'apparecchio dice se la pompa l'ha presa;
- **no** (*Non ora*, qualunque altro pulsante, o nessuna risposta): non si
  invia nulla. La proposta resta in sospeso in Home Assistant, dove il pulsante
  proprio della pompa *Applica la dose proposta* funziona ancora, e *Applica
  comunque* resta sulla pagina e sulla card fino alla misura successiva di quel
  parametro.

Una proposta che non è più quella attuale (un test più recente registrato nel
frattempo, un'altra dose impostata sulla pompa) viene rifiutata quando la si
accetta: non si applica nulla e l'apparecchio lo dice. Misurare di nuovo, o
guardare la pompa in Home Assistant.

Cosa serve: le integrazioni reeftank, redsea e aquamedic in una versione che
abbia il consiglio di dose (`reeftank.dose_advice` in *Strumenti per
sviluppatori > Azioni*); la pompa collocata nell'acquario reeftank, in
*dosaggio assistito* sul parametro, con la sua concentrazione e il volume
d'acqua noti; e, come per registrare i valori, l'apparecchio autorizzato a
eseguire azioni di Home Assistant (un'opzione dell'apparecchio
nell'integrazione ESPHome). Con un reeftank più vecchio il valore viene
comunque registrato, senza tendenza da Home Assistant né dose.

Senza Home Assistant, l'apparecchio confronta con l'ultimo valore che ha
conservato lui stesso per quel parametro (la pagina lo dice); i valori
aspettano e vengono inviati alla riconnessione, e la dose viene chiesta allora
per l'ultimo.

Per qualunque altra destinazione, un'automazione sull'evento
`esphome.reef_colorimeter_measurement` chiama l'azione desiderata (per esempio
`redsea.record_measurement`). Nel YAML, il trigger `on_dose` del componente
dice cosa ha risposto una pompa e che fine ha fatto una proposta (un bip, una
frase parlata: vedere `esphome/README.md`).

### Voce

Con il pacchetto `speaker` l'apparecchio è un lettore multimediale di Home
Assistant. Il blueprint `homeassistant/reef_colorimeter_voice.yaml` dice la
frase scelta («Lo iodio è pronto per la misura») alla fine di ogni timer, con
qualunque sintesi vocale, su qualunque altoparlante: quello dell'apparecchio, o
uno smart speaker nella stanza se l'apparecchio ha solo un cicalino.

Senza Home Assistant, i pacchetti `voice-fr` e `voice-en` fanno lo stesso con
frasi conservate nel firmware («Nitrate is ready for the measurement»), una per
parametro comune. La voce è un sintetizzatore libero, piuttosto meccanico:
`tools/make_voice.py` le rigenera, e i file di `esphome/voice/` si possono
sostituire con i propri.

### MQTT

Il pacchetto `mqtt` pubblica inoltre i risultati (`<nome>/measurement`) e i
timer (`<nome>/timer`).

## 8. Limiti noti

- Mai provato su hardware: l'ordine dei colori del decodificatore JPEG
  (*Scambia rosso e blu* nelle Impostazioni se i colori letti sono sbagliati),
  l'esposizione bloccata, i tempi dei pulsanti, il suono e l'amplificatore I2S
  sono da convalidare. Il pacchetto `speaker` e le altre opzioni di
  `test-all-options` sono stati convalidati da ESPHome, non compilati.
- Le zone delle scale e i tempi di reazione del catalogo (iodio 20 min,
  nitrato 9 min) sono segnati come «non verificati»; il nitrito non ha un tempo
  nel catalogo: inserire il proprio.
- La soglia della camera vuota, la scheda di memoria, l'interruttore del
  cassetto e la voce registrata non hanno ancora visto hardware.
- Gli alloggiamenti dell'interruttore reed, del magnete e della scheda del
  caricatore sono disegnati secondo le misure comuni di questi componenti,
  senza averli in mano: misurare i propri prima di stampare.
- Il supporto della scheda segue le misure prese su una scheda Freenove;
  quelle della fotocamera (altezza della sua base quadrata, diametro della sua
  parte rotonda) sono state lette da foto. Non è ancora stato stampato:
  aspettarsi di doverlo adattare dopo una prima prova.
- Tendenza e dose proposta: verificate con il codice reale delle tre
  integrazioni in un Home Assistant di prova (un valore registrato, la testa
  ReefDose e il canale Reefdoser che rispondono, la dose impostata su una pompa
  simulata) e con l'apparecchio simulato per la pagina e la card; il lato
  firmware compila ma non ha mai parlato con un Home Assistant reale, e nessuna
  dose è mai stata impostata così su una pompa reale. Verificare le prime sulla
  pompa.
- La pagina non ha password per impostazione predefinita (`username` /
  `password` sotto `reef_colorimeter:`). Chiunque possa aprirla può accettare
  una dose proposta.

## 9. Sviluppo

```
make -C test/host                    # colour reading, timers, buttons, simulated chamber
python3 tools/mock_device.py         # pretend device: the page on http://127.0.0.1:8765
python3 test/page/test_page.py       # the page in a browser (Playwright)
python3 test/page/test_card.py       # the Lovelace card, same
esphome compile esphome/builds/freenove-oled096.yaml
python3 tools/video/make_video.py --lang fr en   # the assembly and use video (with Home Assistant and assisted dosing), one file per language (after freecadcmd tools/video/export_meshes.py)
freecadcmd cad/generate_chamber.py && freecadcmd cad/validate_chamber.py
```
