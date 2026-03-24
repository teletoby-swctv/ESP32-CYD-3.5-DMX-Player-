# DMX Player – ESP32 CYD 3.5"

🇩🇪 [Deutsch](#deutsch) | 🇬🇧 [English](#english)

---

## Deutsch

### Beschreibung

Ein vollständiger DMX512-Player für das **ESP32 CYD 3.5" Display** (ESP32-2432S035, 480×320 Pixel) mit Touchscreen-Bedienung. Das Gerät ermöglicht das manuelle Steuern einzelner DMX-Kanäle, das Speichern von Szenen in Presets sowie das automatische Abspielen einer Playlist mit konfigurierbarem Fade-Effekt.

---

### Funktionen

**Manuelle Kanalsteuerung**
- Kanal 1–512 auswählen: +1 / -1 / +10 / -10
- Wert setzen per Schnellwahl: 0% / 25% / 50% / 75% / 100%
- Stufenloser Slider für präzise Werteingabe (0–255)
- Alle 512 Kanäle auf 100% oder 0% setzen (ALL 100 / ALL 0)
- DMX-Ausgabe ein-/ausschalten (START/STOP)

**Preset-Speicher (10 Bänke)**
- 10 Speicherbänke für komplette DMX-Szenen (alle 512 Kanäle)
- STORE: Aktuelle Szene in einer Bank speichern
- CLR: Eine Bank löschen
- Abruf durch einfaches Antippen einer Bank
- Permanente Speicherung im internen Flash (Preferences)

**Playlist-Player**
- Beliebige Reihenfolge der Bänke definieren (z.B. 1→3→5→2→4→3→2)
- Bänke können mehrfach in der Playlist erscheinen
- Play / Pause / Stop
- Sanfter Fade-Übergang zwischen Bänken (0–5s oder 0–50s mit x10)
- Einstellbare Haltezeit pro Bank (0–5s oder 0–50s mit x10)
- Autostart: Player startet automatisch beim Einschalten wenn er beim letzten Ausschalten aktiv war
- Playlist, Speed und Fade werden permanent gespeichert

---

### Hardware

- **ESP32 CYD 3.5"** (ESP32-2432S035, ST7796 Display, XPT2046 Touch)
- **MAX485 RS485-Modul**

#### Verdrahtung

| ESP32 CYD 3.5" | MAX485 Modul |
|----------------|--------------|
| GPIO 22 (TX2)  | DI           |
| GPIO 27        | DE + RE      |
| 3.3V oder 5V   | VCC          |
| GND            | GND          |

> DE und RE am MAX485 müssen zusammen auf GPIO 27 verbunden werden.

---

### Benötigte Bibliotheken

| Bibliothek | Bezugsquelle |
|---|---|
| TFT_eSPI | Arduino Library Manager |
| Dmx_ESP32 | [github.com/devarishi7/Dmx_ESP32](https://github.com/devarishi7/Dmx_ESP32) |
| Preferences | Im ESP32 Arduino Core enthalten |

### TFT_eSPI User_Setup.h

```cpp
#define ST7796_DRIVER
#define TFT_WIDTH  320
#define TFT_HEIGHT 480
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   27
#define TOUCH_CS 33
#define TFT_BACKLIGHT_ON HIGH
#define SPI_FREQUENCY        40000000
#define SPI_READ_FREQUENCY   20000000
#define SPI_TOUCH_FREQUENCY   2500000
```

---

### Bedienungsanleitung

#### Manuelle Steuerung

| Element | Funktion |
|---|---|
| CH +10 / CH -10 | Kanal um 10 erhöhen / verringern |
| CH + / CH - | Kanal um 1 erhöhen / verringern |
| 0% / 25% / 50% / 75% / 100% | Schnellwahl für Kanalwert |
| Slider (grün) | Stufenlose Werteingabe (0–255) |
| ALL 100 | Alle 512 Kanäle auf 255 setzen |
| ALL 0 | Alle 512 Kanäle auf 0 setzen |
| START / STOP | DMX-Ausgabe ein-/ausschalten |

#### Preset speichern und abrufen

1. Gewünschte Szene mit den Kanalreglern einstellen
2. **STORE** drücken → Button zeigt "Wohin?"
3. Eine der 10 Bänke (01–10) antippen → Szene wird gespeichert (Bank leuchtet grün)
4. Zum Abrufen: Bank direkt antippen

#### Bank löschen

1. **CLR** drücken → Button zeigt "Wohin?"
2. Gewünschte Bank antippen → Bank wird gelöscht (grau)

#### Playlist erstellen

1. **Playlist** drücken → Modus aktiv
2. Bänke in gewünschter Reihenfolge antippen (auch mehrfach möglich)
3. **Playlist** erneut drücken → Playlist wird gespeichert

#### Playlist löschen

1. **Playlist** drücken
2. **CLR** drücken → Playlist wird sofort gelöscht

#### Player bedienen

| Button | Funktion |
|---|---|
| Play | Playlist abspielen (Loop) |
| Pause | Aktuellen Step einfrieren / fortsetzen |
| Stop | Playback stoppen, alle Kanäle auf 0 |
| Speed Slider | Haltezeit pro Bank (0–5s, mit x10: 0–50s) |
| Fade Slider | Übergangszeit zwischen Bänken (0–5s, mit x10: 0–50s) |
| x10 | Multipliziert den jeweiligen Slider-Bereich mit 10 |

#### Farbbedeutung der Bank-Buttons

| Farbe | Bedeutung |
|---|---|
| Grau | Leer, kein Preset gespeichert |
| Grün | Preset vorhanden |
| Blau | In der Playlist |
| Orange | Gerade aktiv im Player |

---

### Getestete Versionen

- ESP32 Arduino Core: **3.3.7**
- Dmx_ESP32: aktuelle Version von GitHub
- TFT_eSPI: aktuelle Version

---

## English

### Description

A full-featured DMX512 Player for the **ESP32 CYD 3.5" display** (ESP32-2432S035, 480×320 pixels) with touchscreen interface. The device allows manual control of individual DMX channels, saving scenes to presets, and automatic playlist playback with configurable fade transitions.

---

### Features

**Manual channel control**
- Select channels 1–512: +1 / -1 / +10 / -10
- Set values via quick select: 0% / 25% / 50% / 75% / 100%
- Continuous slider for precise value input (0–255)
- Set all 512 channels to 100% or 0% (ALL 100 / ALL 0)
- Enable/disable DMX output (START/STOP)

**Preset memory (10 banks)**
- 10 memory banks for complete DMX scenes (all 512 channels)
- STORE: Save current scene to a bank
- CLR: Delete a bank
- Recall by simply tapping a bank
- Permanent storage in internal flash (Preferences)

**Playlist player**
- Define any order of banks (e.g. 1→3→5→2→4→3→2)
- Banks can appear multiple times in the playlist
- Play / Pause / Stop
- Smooth fade transition between banks (0–5s or 0–50s with x10)
- Adjustable hold time per bank (0–5s or 0–50s with x10)
- Autostart: Player starts automatically on power-up if it was active when last switched off
- Playlist, speed and fade are permanently saved

---

### Hardware

- **ESP32 CYD 3.5"** (ESP32-2432S035, ST7796 display, XPT2046 touch)
- **MAX485 RS485 module**

#### Wiring

| ESP32 CYD 3.5" | MAX485 Module |
|----------------|---------------|
| GPIO 22 (TX2)  | DI            |
| GPIO 27        | DE + RE       |
| 3.3V or 5V     | VCC           |
| GND            | GND           |

> DE and RE on the MAX485 must be connected together to GPIO 27.

---

### Required Libraries

| Library | Source |
|---|---|
| TFT_eSPI | Arduino Library Manager |
| Dmx_ESP32 | [github.com/devarishi7/Dmx_ESP32](https://github.com/devarishi7/Dmx_ESP32) |
| Preferences | Included in ESP32 Arduino Core |

### TFT_eSPI User_Setup.h

```cpp
#define ST7796_DRIVER
#define TFT_WIDTH  320
#define TFT_HEIGHT 480
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   27
#define TOUCH_CS 33
#define TFT_BACKLIGHT_ON HIGH
#define SPI_FREQUENCY        40000000
#define SPI_READ_FREQUENCY   20000000
#define SPI_TOUCH_FREQUENCY   2500000
```

---

### User Manual

#### Manual control

| Element | Function |
|---|---|
| CH +10 / CH -10 | Increase / decrease channel by 10 |
| CH + / CH - | Increase / decrease channel by 1 |
| 0% / 25% / 50% / 75% / 100% | Quick value selection |
| Slider (green) | Continuous value input (0–255) |
| ALL 100 | Set all 512 channels to 255 |
| ALL 0 | Set all 512 channels to 0 |
| START / STOP | Enable / disable DMX output |

#### Saving and recalling presets

1. Set the desired scene using the channel controls
2. Press **STORE** → button shows "Wohin?" (Where to?)
3. Tap one of the 10 banks (01–10) → scene is saved (bank lights up green)
4. To recall: tap the bank directly

#### Deleting a bank

1. Press **CLR** → button shows "Wohin?" (Where to?)
2. Tap the desired bank → bank is deleted (grey)

#### Creating a playlist

1. Press **Playlist** → mode is active
2. Tap banks in the desired order (multiple times allowed)
3. Press **Playlist** again → playlist is saved

#### Deleting a playlist

1. Press **Playlist**
2. Press **CLR** → playlist is immediately deleted

#### Using the player

| Button | Function |
|---|---|
| Play | Play playlist (loop) |
| Pause | Freeze current step / resume |
| Stop | Stop playback, set all channels to 0 |
| Speed slider | Hold time per bank (0–5s, with x10: 0–50s) |
| Fade slider | Transition time between banks (0–5s, with x10: 0–50s) |
| x10 | Multiplies the respective slider range by 10 |

#### Bank button color meanings

| Color | Meaning |
|---|---|
| Grey | Empty, no preset saved |
| Green | Preset available |
| Blue | In the playlist |
| Orange | Currently active in player |

---

### Tested versions

- ESP32 Arduino Core: **3.3.7**
- Dmx_ESP32: latest version from GitHub
- TFT_eSPI: latest version

---

## License

MIT License – feel free to use and modify.
