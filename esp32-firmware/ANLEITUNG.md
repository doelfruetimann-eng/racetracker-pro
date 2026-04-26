# TBS RaceTracker Pro — ESP32-C6 Setup

## Hardware
- Waveshare ESP32-C6 1.47" Display (172x320, ST7789)
- USB-C Datenkabel

## Software installieren

### 1. Arduino IDE 2
Download: https://www.arduino.cc/en/software

### 2. ESP32 Board Package
- Arduino IDE → Einstellungen → Zusätzliche Boardverwalter-URLs:
  `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
- Werkzeuge → Board → Boardverwalter → "esp32" suchen → installieren (v3.x)

### 3. Libraries
Werkzeuge → Bibliotheken verwalten:
- **TFT_eSPI** (by Bodmer)
- **ArduinoJson** (by Benoit Blanchon)
- **WebSockets** (by Markus Sattler)
- **NimBLE-Arduino** (by h2zero)

### 4. TFT_eSPI konfigurieren
1. Library-Ordner finden: `~/Documents/Arduino/libraries/TFT_eSPI/`
2. `Setup701_C6_WS_ST7789_172x320.h` in den Ordner `User_Setups/` kopieren
3. `User_Setup_Select.h` öffnen und hinzufügen:
   ```
   #include <User_Setups/Setup701_C6_WS_ST7789_172x320.h>
   ```
4. Alle anderen `#include` Zeilen in `User_Setup_Select.h` auskommentieren

### 5. Board einstellen
- Werkzeuge → Board: **ESP32C6 Dev Module**
- USB CDC On Boot: **Enabled**
- Flash Size: **4MB**
- Partition Scheme: **Default 4MB**
- Upload Speed: **921600**

## Flashen

1. USB-C Kabel anschliessen
2. **BOOT** Taste gedrückt halten → **RESET** kurz drücken → **BOOT** loslassen
3. Arduino IDE → Upload (→ Pfeil)
4. Warten bis "Hard resetting via RTS pin..." erscheint
5. RESET drücken

## Betrieb

Nach dem Flash:
1. ESP32 startet WiFi Hotspot **"RaceTracker-Pro"** (Passwort: `fpvracing`)
2. Display zeigt Boot-Screen → BLE Scan
3. TBS RaceTracker einschalten (3s Button halten)
4. ESP32 verbindet automatisch
5. Rundenzeiten erscheinen auf dem Display

### Web-App
- Handy/Laptop mit WiFi "RaceTracker-Pro" verbinden
- Browser: `http://192.168.4.1`
- Zeiten werden live per WebSocket gestreamt
