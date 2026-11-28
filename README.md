# Pico Chord Synth 🎹

Syntezator akordowy DIY na **Raspberry Pi Pico 2 W**: 7 przycisków gra akordy tonacji, a joystick dokłada do nich kolor (7, 9, sus, dur/moll…). Do tego tryby strum i arpeggio, bas pod akordem, płynne przejścia między akordami (voice leading), 8 brzmień oraz efekty chorus, delay i reverb. Projekt inspirowany kieszonkowymi syntezatorami akordowymi, ale z własnym kodem i własnymi brzmieniami.

> **Nie znasz się na elektronice? Spokojnie.** Idź po kolei: [1. Zakupy](#1-co-potrzebujesz) → [2. Podłączenie](#2-podłączenie-krok-po-kroku) → [3. Wgranie programu](#3-wgranie-programu) → [4. Jak grać](#4-jak-grać).

---

## 1. Co potrzebujesz

Masz już:

| Część | Do czego |
|---|---|
| Raspberry Pi Pico 2 W | „mózg” |
| Fioletowy moduł **PCM5102A** (GY-PCM5102) | przetwornik dźwięku, wyjście słuchawkowe/liniowe 3.5 mm |
| OLED 0.96" 128×64 (4 piny: GND VDD SCK SDA) | ekran |
| Płytka „8 Push Buttons” (K1–K8, G) | 7 akordów i przycisk FN |
| Joystick (GND, +5V, VRx, VRy, SW) | kolory akordów i nawigacja |
| 2× potencjometr B10K | gałki do brzmienia |

Dokup:

- **Płytkę stykową** (breadboard, 830 pól) i **przewody dupont**: żeńsko-żeńskie oraz męsko-żeńskie, po ~20 szt.
- **Kabel USB** (micro-USB w Pico 2 W) z przesyłem danych, nie tylko do ładowania.
- **Słuchawki albo aktywny głośnik** z wtykiem jack 3.5 mm.
- Jeśli Pico nie ma przylutowanych pinów: wersję **Pico 2 WH** (z pinami) albo lutownicę. Moduł PCM5102 zwykle przychodzi z luźnymi pinami do przylutowania.
- Potencjometry mają nóżki do płytki stykowej, więc wystarczą przewody męsko-żeńskie.

### Większe przyciski (te na płytce są małe)

| Opcja | Gdzie | Uwagi |
|---|---|---|
| **Przyciski arcade 24/30 mm, zestaw z kabelkami** | Allegro / AliExpress: szukaj „przyciski arcade 30mm zestaw kable” (~60–120 zł za 10–20 szt.) | **Polecane na start.** Kabelki na szybkozłączkach, bez lutowania. Montujesz w pudełku (otwór 24 lub 30 mm), jeden przewód do pinu GP, drugi do GND |
| Arcade 33 mm z podświetleniem | Botland, dział „duże przyciski” (~6–10 zł/szt.) | Solidne |
| Sanwa OBSF-30 | sklepy arcade, elecena.pl (~20–26 zł/szt.) | Najlepsza jakość, cicha praca |
| Tact switch 12×12 mm z kolorowymi nakładkami | Botland (~15–20 zł za 15 szt.) | Najtaniej, wchodzą prosto w płytkę stykową |

Każdy z tych przycisków podłączasz tak samo jak obecną płytkę: **jedna nóżka do pinu GP, druga do GND**. Program nic więcej nie wymaga.

---

## 2. Podłączenie krok po kroku

> ⚠️ **Zanim zaczniesz:** odłącz USB. Joystick podłącz do **3.3 V, nie do 5 V**, mimo że ma pin opisany „+5V”. Wejścia Pico wytrzymują maksymalnie 3.3 V.

Numer **pinu fizycznego** to pozycja na płytce Pico. Pin 1 (GP0) jest w rogu przy złączu USB, a numeracja idzie w dół lewej strony (1–20), potem w górę prawej (21–40). Spód Pico 2 W ma nadrukowane nazwy GPxx.

### 2.1 Szyny zasilania na płytce stykowej
1. **Pin 38 (GND)** łączysz z niebieską szyną „−”. To jest wspólna masa.
2. **Pin 36 (3V3 OUT)** łączysz z czerwoną szyną „+”. To jest 3.3 V.

### 2.2 Moduł dźwięku PCM5102A (fioletowy)

| PCM5102 | Pico 2 W | pin fizyczny |
|---|---|---|
| VIN | **VBUS (5 V z USB)** | 40 |
| GND | GND | szyna „−” |
| **SCK** | **GND** (ważne!) | szyna „−” |
| BCK | GP16 | 21 |
| LCK | GP17 | 22 |
| DIN | GP18 | 24 |

**Zworki z tyłu modułu**: to najczęstszy powód braku dźwięku. Z tyłu są 4 pola lutownicze 1–4, każde łączysz kroplą cyny ze stroną **H** albo **L**:

| Pole | Ustawienie |
|---|---|
| 1 (FLT) | **L** |
| 2 (DEMP) | **L** |
| 3 (XSMT) | **H** ← tylko to jedno jest na „H”; bez tego DAC jest wyciszony! |
| 4 (FMT) | **L** |

Na wielu modułach zworki są już ustawione fabrycznie, więc najpierw obejrzyj spód. Słuchawki albo głośnik wpinasz w gniazdo **LINE OUT**.

### 2.3 Ekran OLED

| OLED | Pico 2 W | pin |
|---|---|---|
| GND | GND | szyna „−” |
| VDD | 3V3 | szyna „+” |
| SCK | GP5 | 7 |
| SDA | GP4 | 6 |

### 2.4 Płytka 8 przycisków

| Płytka | Pico 2 W | pin | funkcja |
|---|---|---|---|
| K1 | GP6 | 9 | akord I |
| K2 | GP7 | 10 | akord ii |
| K3 | GP8 | 11 | akord iii |
| K4 | GP9 | 12 | akord IV |
| K5 | GP10 | 14 | akord V |
| K6 | GP11 | 15 | akord vi |
| K7 | GP12 | 16 | akord vii |
| K8 | GP13 | 17 | **FN** (ustawienia) |
| G | GND | szyna „−” | |

### 2.5 Joystick

| Joystick | Pico 2 W | pin |
|---|---|---|
| GND | GND | szyna „−” |
| +5V | **3V3** (nie 5 V!) | szyna „+” |
| VRx | GP26 | 31 |
| VRy | GP27 | 32 |
| SW | GP14 | 19 |

### 2.6 Dwa potencjometry (sprytne połączenie)

Pico 2 W ma tylko **3 wejścia analogowe**, a Ty masz 4 elementy analogowe (2 osie joysticka i 2 gałki). Dlatego oba potencjometry dzielą jedno wejście, a program zasila je na zmianę. Dodatkowe części nie są potrzebne.

Potencjometr ma 3 nóżki: lewą, **środkową** i prawą.

| | lewa nóżka | środkowa | prawa nóżka |
|---|---|---|---|
| **Gałka 1** | GP3 (pin 5) | **GP28 (pin 34)** | GP2 (pin 4) |
| **Gałka 2** | GP22 (pin 29) | **GP28 (pin 34)** | GP21 (pin 27) |

Obie środkowe nóżki łączysz razem i prowadzisz do GP28. Jeśli gałka działa „odwrotnie” (w prawo zmniejsza), zamień miejscami jej lewą i prawą nóżkę.

### 2.7 Schemat zbiorczy

```
                       ┌──────── USB ────────┐
        (GP0)  pin 1 ──┤●                   ●├── pin 40 VBUS ── PCM5102 VIN
        (GP1)  pin 2 ──┤●                   ●├── pin 39 VSYS
         GND   pin 3 ──┤●                   ●├── pin 38 GND ─── szyna "−"
 POT1 prawa ← GP2  4 ──┤●                   ●├── pin 37 3V3_EN
 POT1 lewa  ← GP3  5 ──┤●                   ●├── pin 36 3V3 ─── szyna "+"
 OLED SDA   ← GP4  6 ──┤●                   ●├── pin 35 ADC_VREF
 OLED SCK   ← GP5  7 ──┤●                   ●├── pin 34 GP28 ── środki POT1+POT2
         GND   pin 8 ──┤●                   ●├── pin 33 AGND
 K1         ← GP6  9 ──┤●                   ●├── pin 32 GP27 ── joystick VRy
 K2         ← GP7 10 ──┤●   Pico 2 W        ●├── pin 31 GP26 ── joystick VRx
 K3         ← GP8 11 ──┤●   (widok z góry)  ●├── pin 30 RUN
 K4         ← GP9 12 ──┤●                   ●├── pin 29 GP22 ── POT2 lewa
         GND  pin 13 ──┤●                   ●├── pin 28 GND
 K5        ← GP10 14 ──┤●                   ●├── pin 27 GP21 ── POT2 prawa
 K6        ← GP11 15 ──┤●                   ●├── pin 26 GP20
 K7        ← GP12 16 ──┤●                   ●├── pin 25 GP19
 K8 (FN)   ← GP13 17 ──┤●                   ●├── pin 24 GP18 ── PCM5102 DIN
         GND  pin 18 ──┤●                   ●├── pin 23 GND
 joy SW    ← GP14 19 ──┤●                   ●├── pin 22 GP17 ── PCM5102 LCK
          (GP15)  20 ──┤●                   ●├── pin 21 GP16 ── PCM5102 BCK
                       └─────────────────────┘
```

Jeśli chcesz podłączyć coś inaczej, zmień numery pinów w [`src/config.h`](src/config.h) i przebuduj program.

---

## 3. Wgranie programu

1. Pobierz plik **`pico_chord_synth.uf2`**. Dostałeś go ode mnie, a znajdziesz go też na GitHubie: zakładka **Actions** → ostatni build → **Artifacts**.
2. **Przytrzymaj biały przycisk BOOTSEL** na Pico i, trzymając go, podłącz USB do komputera.
3. Pojawi się dysk **RP2350**. Przeciągnij na niego plik `.uf2`.
4. Pico sam się zrestartuje. Na ekranie pojawi się „1 DREAM PAD”, a komputer wykryje urządzenie MIDI **„Pico Chord Synth”**.

> Przy włączaniu **nie ruszaj joysticka**: program kalibruje wtedy jego środek.

**Brak dźwięku?** Sprawdź po kolei:
1. Zworkę 3 (XSMT) na **H**.
2. Czy **SCK jest podłączony do GND**.
3. Kolejność BCK, LCK i DIN.
4. Czy wtyk siedzi w LINE OUT.
5. Czy głośność nie jest na zerze: klikaj joystick, aż pojawi się strona gałek **MASTER**, i przekręć gałkę 2.

**Joystick działa odwrotnie** (góra/dół albo lewo/prawo zamienione)? Zmień `kJoyInvertY` albo `kJoyInvertX` w [`src/config.h`](src/config.h).

**Ekran nic nie pokazuje?** Zamień przewody SDA i SCK. Niektóre ekrany 1.3" mają inny układ (SH1106), a ten program obsługuje 0.96" SSD1306.

### Budowanie samemu (opcjonalnie)
Na Linuxie lub w WSL:
```bash
sudo apt install cmake gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib
```
```bash
git clone -b 2.2.0 https://github.com/raspberrypi/pico-sdk ~/pico-sdk && git -C ~/pico-sdk submodule update --init lib/tinyusb
```
```bash
PICO_SDK_PATH=~/pico-sdk cmake -S . -B build && cmake --build build -j
```
Test na komputerze bez Pico (renderuje `build-host/demo.wav`):
```bash
./tests/run_host_tests.sh
```

---

## 4. Jak grać

### 4.1 Najważniejsza zasada: przyciski to akordy, nie pojedyncze nuty

K1–K7 grają **7 akordów tonacji**. W tonacji C-dur są to:

| Przycisk | K1 | K2 | K3 | K4 | K5 | K6 | K7 |
|---|---|---|---|---|---|---|---|
| stopień | I | ii | iii | IV | V | vi | vii° |
| akord | **C** | Dm | Em | **F** | **G** | **Am** | B° |

Wszystkie te akordy pasują do siebie, więc **nie da się zagrać „źle”**. Zmiana tonacji przesuwa cały układ, a palce grają ten sam wzór.

### 4.2 Joystick, czyli kolor akordu

Wychyl joystick w czasie trzymania akordu. Możesz też wychylić go wcześniej, a potem nacisnąć przycisk.

```
               ↑ dur ↔ moll
    ↖ nona (9)              ↗ septyma dominantowa (7)
← sus2           [ akord ]            → septyma (maj7 / m7)
    ↙ seksta (6)            ↘ add9
               ↓ sus4
```

- **→ septyma**: najprostszy sposób na „jazzowe”, miękkie brzmienie (Cmaj7, Am7).
- **↓ sus4 → puść**: napięcie i rozwiązanie. Zagraj G z joystickiem w dół, a potem puść joystick.
- **↑ dur/moll**: na przykład K2 z ↑ daje D-dur zamiast Dm, czyli efektowny „pożyczony” akord.
- **↗ 7**: dominanta. K5 z ↗ to G7, który mocno ciągnie do C (K1).

### 4.3 Przycisk FN (K8): trzymaj i naciśnij

| FN + … | działanie |
|---|---|
| K1 / K2 | poprzednie / następne **brzmienie** |
| K3 | tryb: **CHORD** (akord), **STRUM** (szarpnięcie jak gitara), **ARP** (arpeggio) |
| K4 | wzór arpeggio: UP, DOWN, UP-DN, RANDOM |
| K5 | **bas** pod akordem (włącz/wyłącz) |
| K6 | **voice leading**: akordy płynnie przechodzą jeden w drugi (zalecane: ON) |
| K7 | **LATCH**: akord gra dalej po puszczeniu przycisku |
| joystick ← → | **tonacja** w dół / w górę (C, C#, D…) |
| joystick ↑ ↓ | **oktawa** |
| klik joysticka | **dur / moll** (tonacja molowa: K1 = Am w a-moll) |
| samo stuknięcie FN | **STOP**: wycisza wszystko |

### 4.4 Gałki

**Klik joysticka** przełącza stronę gałek. Nazwa strony pojawia się na ekranie.

| Strona | Gałka 1 | Gałka 2 |
|---|---|---|
| TONE | CUTOFF: jasność (ciemno ↔ jasno) | REVERB: pogłos (przestrzeń) |
| MOTION | SPEED: tempo arpeggio / szybkość strum | DELAY: echo |
| COLOR | TIMBRE: rozstrojenie / „ostrość” FM | CHORUS: szerokość, „analogowość” |
| SHAPE | ATTACK: narastanie | RELEASE: wybrzmiewanie |
| FILTER | RESO: rezonans („piszczenie”) | F.ENV: „wah” na początku dźwięku |
| AMP | DECAY | SUSTAIN |
| MASTER | D.TIME: czas echa | VOLUME: głośność |

Po zmianie strony gałka nie skacze. Parametr zaczyna się zmieniać dopiero wtedy, gdy przekręcisz gałkę przez jego aktualną wartość („pickup”). Kreska pod paskiem pokazuje, gdzie jest gałka.

### 4.5 Brzmienia

| # | Nazwa | Charakter | Najlepiej do |
|---|---|---|---|
| 1 | DREAM PAD | szeroki, miękki pad | długie akordy, tło |
| 2 | JUNO POLY | klasyczny syntezator lat 80. z chorusem | pop, synthwave |
| 3 | E-PIANO | pianino elektryczne (FM) | lo-fi, neo-soul, akordy 7/9 |
| 4 | GLASS BELL | dzwonki, szkło | arpeggio, melodie |
| 5 | STRINGS | smyczki | powolne progresje |
| 6 | ORGAN | organy | gospel, rock |
| 7 | PLUCK | krótkie „szarpnięcie” | arpeggio, rytm |
| 8 | SOFT TRI | delikatny, okrągły | ballady, ambient |

### 4.6 Progresje na start (tonacja C-dur)

| Styl | Przyciski | Akordy |
|---|---|---|
| Pop „4 akordy” | K1 → K5 → K6 → K4 | C – G – Am – F |
| Smutny pop | K6 → K4 → K1 → K5 | Am – F – C – G |
| Lo-fi / jazz (joystick →) | K2 → K5 → K1 | Dm7 – G7 – Cmaj7 |
| Lata 50. | K1 → K6 → K4 → K5 | C – Am – F – G |
| Epicko (a-moll: FN+klik) | K1 → K6 → K3 → K7 | Am – F – C – G |
| Kanon | K1 → K5 → K6 → K3 → K4 → K1 → K4 → K5 | |

Graj każdy akord przez **4 równe uderzenia** (licz „raz-dwa-trzy-cztery”) i dopiero wtedy przechodź dalej.

### 4.7 Granie na żywo: przepisy

**Ambient na start (bardzo łatwe)**
1. Wybierz brzmienie DREAM PAD (FN+K1/K2), włącz LATCH (FN+K7).
2. Na stronie TONE ustaw REVERB wysoko, a CUTOFF w połowie.
3. Graj K1 → K6 → K4 → K5 co ~4 sekundy. Dzięki LATCH nie musisz trzymać przycisków.
4. Powoli kręć CUTOFF w górę, żeby utwór się „otwierał”, a na końcu w dół.

**Arpeggio „taneczne”**
1. Wybierz PLUCK albo GLASS BELL i ustaw tryb ARP (FN+K3), wzór UP-DN (FN+K4).
2. Na stronie MOTION ustaw SPEED na ~120–140 bpm i DELAY na ~30%.
3. Zmieniaj akordy co 2 takty. Joystick → dodaje septymę i melodia od razu robi się ciekawsza.
4. Budowanie napięcia: na stronie FILTER podkręć RESO, a potem przejedź CUTOFF z dołu do góry.

**Gitarowe strum**
1. Wybierz E-PIANO albo JUNO POLY i ustaw tryb STRUM.
2. SPEED ustawia, jak szybko „przeciągasz” po strunach: wolniej brzmi bardziej balladowo.
3. Rytm wystukuj przyciskami, na przykład „raz, raz-i, i-dwa”.

**Złote zasady**
- **Voice leading ON** i **BAS ON** dają pełne, profesjonalne brzmienie przy niewielkim wysiłku.
- **Mniej znaczy więcej:** 4 akordy i 1 kolor z joysticka wystarczą na cały utwór.
- **Przejście:** w ostatnim takcie przed powrotem do K1 zagraj K5 z ↗ (dominanta 7).
- **Koniec utworu:** zostaw akord K1 z → (maj7), podkręć REVERB i stuknij FN (STOP), gdy wybrzmi.
- **Zmiana tonacji w trakcie** (FN + →) o jeden ton w górę na ostatni refren to stary, skuteczny trik.

### 4.8 Z komputerem lub telefonem (USB-MIDI)
Pico jest widziane jako urządzenie MIDI **„Pico Chord Synth”**:
- Akordy grane przyciskami są **wysyłane jako nuty MIDI**, więc możesz je nagrywać w DAW (Ableton, FL Studio, Reaper, BandLab, GarageBand z przejściówką USB).
- Pico **gra nuty przychodzące** z klawiatury MIDI lub DAW, czyli działa też jako moduł brzmieniowy.
- Gałki są sterowalne z DAW przez MIDI CC: 74 cutoff, 71 reso, 73 attack, 72 release, 91 reverb, 93 chorus, 92 delay, 7 głośność i inne (lista w [`src/core/params.cpp`](src/core/params.cpp)). CC 64 to sustain.

---

## 5. Jak to działa (dla ciekawych)

```
 rdzeń 0 (sterowanie)                         rdzeń 1 (dźwięk)
 ┌──────────────────────────┐   kolejka    ┌──────────────────────────────┐
 │ przyciski, joystick, ADC │   zdarzeń    │ 10 głosów:                   │
 │ akordy + voice leading   │ ───────────▶ │  2× oscylator PolyBLEP / FM  │
 │ strum / arpeggio         │ (bez blokad) │  filtr SVF (Cytomic)         │
 │ OLED (I2C+DMA), USB-MIDI │              │  obwiednie ADSR              │
 └──────────────────────────┘              │ chorus → delay → reverb FDN  │
                                           │ → PIO I2S + DMA → PCM5102A   │
                                           └──────────────────────────────┘
```

- **48 kHz / 16 bit stereo**, opóźnienie ~3 ms (2 bufory po 64 próbki).
- Zegar 230.4 MHz to dokładna wielokrotność zegara I2S, więc dźwięk jest bez jittera. Napięcie rdzenia ustawione na 1.15 V.
- Oscylatory **PolyBLEP** zmniejszają aliasing („cyfrowe piski”). Filtr to **SVF Andy'ego Simpera**: stabilny przy każdej modulacji.
- Cała ścieżka audio działa z **RAM**, nie z flash, więc nie ma zacięć przy dostępie do pamięci.
- Ekran wysyłany jest przez **DMA**, dzięki czemu przyciski reagują bez opóźnień.
- Uwzględnione erratum **RP2350-E9**: przyciski działają na pull-upach, a nieużywane piny potencjometrów mają wyłączone wejście.
- Obciążenie procesora audio widać w menu FN (CPU %).

| Plik | Zawartość |
|---|---|
| `src/config.h` | piny i ustawienia sprzętu |
| `src/core/synth.*` | silnik dźwięku i efekty |
| `src/core/presets.cpp` | brzmienia (łatwo dodać własne) |
| `src/core/chords.*` | teoria akordów, voice leading |
| `src/core/ui.*` | logika gry i ekranu |
| `src/hw/*` | sterowniki: I2S, OLED, przyciski/ADC, USB-MIDI |
| `tests/` | testy na PC i render demo do WAV |

### Pomysły na dalszy rozwój
- **WiFi**: edytor brzmień w przeglądarce telefonu albo MIDI przez sieć.
- Zapisywanie własnych brzmień w pamięci flash.
- Looper i automat perkusyjny.
- Obudowa (karton, sklejka, druk 3D) z dużymi przyciskami arcade.
