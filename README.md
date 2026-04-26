# RaceTracker Pro — ESP32-C6 BLE Bridge for TBS RaceTracker

ESP32-C6-basierte Bridge für den **TBS RaceTracker** (FPV-Drone-Racing). Liest Rundenzeiten via BLE, zeigt sie auf einem Display an und streamt live via WebSocket an eine Web-App.

> Hardware-Hobby-Projekt. Open Source unter MIT.

---

## Features

- **BLE-Anbindung** an TBS RaceTracker (NimBLE-Arduino)
- **172×320 Display** (Waveshare ESP32-C6 1.47", ST7789) zeigt aktuelle + letzte Rundenzeiten
- **WiFi Access Point** „RaceTracker-Pro" — Handy/Laptop verbinden, browserbasierte Web-App
- **WebSocket-Streaming** — Web-App sieht Zeiten live ohne Reload
- **TTS-Ansage** der Rundenzeit (im Web-App)

---

## Hardware

| Bauteil | Detail |
|---|---|
| Microcontroller | Waveshare ESP32-C6 1.47" Display (172×320, ST7789) |
| Verbindung | USB-C Datenkabel (kein Charge-only!) |
| Optional | 3D-gedrucktes Gehäuse (`gehaeuse/racetracker_case_v2.scad`, OpenSCAD) |

Bezugsquelle ESP32-C6 Display: [Waveshare](https://www.waveshare.com/esp32-c6-lcd-1.47.htm) oder Aliexpress.

---

## Projekt-Struktur

```
.
├── esp32-firmware/                 # Arduino-Sketch + TFT_eSPI-Setup
│   ├── racetracker_esp32.ino
│   ├── Setup701_C6_WS_ST7789_172x320.h
│   └── ANLEITUNG.md                # Detail-Setup-Anleitung
├── gehaeuse/                       # 3D-Druck
│   └── racetracker_case_v2.scad    # OpenSCAD-Source
├── racetracker-display-1024x757.html  # Standalone Web-App (für Browser)
├── start-racetracker-mac.sh        # Helper-Script (Web-App lokal öffnen)
├── LICENSE                         # MIT
└── README.md                       # diese Datei
```

---

## Quick Start

### 1. Firmware flashen

Komplette Anleitung in [`esp32-firmware/ANLEITUNG.md`](esp32-firmware/ANLEITUNG.md). Kurzfassung:

1. Arduino IDE 2 + ESP32 Board Package installieren
2. Libraries: `TFT_eSPI`, `ArduinoJson`, `WebSockets`, `NimBLE-Arduino`
3. `Setup701_C6_WS_ST7789_172x320.h` ins TFT_eSPI-Library-Ordner kopieren
4. Board: `ESP32C6 Dev Module`, USB CDC On Boot: `Enabled`
5. Flashen (BOOT halten + RESET drücken)

### 2. Betrieb

1. ESP32 startet WiFi-Hotspot `RaceTracker-Pro` (Passwort: `fpvracing`)
2. TBS RaceTracker einschalten — ESP32 verbindet automatisch via BLE
3. Handy/Laptop mit dem WiFi des ESP32 verbinden
4. Browser: `http://192.168.4.1` → Web-App mit Live-Zeiten

### 3. Gehäuse drucken (optional)

```bash
openscad -o case.stl gehaeuse/racetracker_case_v2.scad
# dann case.stl an den 3D-Drucker
```

---

## Tech-Stack

- **Firmware:** Arduino C++ (~750 Zeilen)
- **BLE:** NimBLE-Arduino v2.5.0
- **Display:** TFT_eSPI + LovyanGFX
- **Web-Server:** ESPAsyncWebServer + WebSockets
- **Web-App:** Vanilla HTML + JS (kein Build-Step)
- **TTS:** Web Speech API (im Browser)

---

## Troubleshooting

**„Verbindung schlägt fehl beim Flashen":**
- Datenkabel statt Charge-only-Kabel
- BOOT-Taste während des Flash-Starts gedrückt halten
- Upload-Speed in Arduino IDE auf 460800 senken

**„BLE findet TBS RaceTracker nicht":**
- TBS RaceTracker neu einschalten (3s Power-Button halten)
- Sicherstellen dass Display-Boot-Screen abgeschlossen ist bevor BLE-Scan startet
- Distance ESP32 ↔ Tracker < 5m

**„Web-App lädt nicht auf 192.168.4.1":**
- WiFi-Verbindung zum ESP32 prüfen (vom Mobile/Laptop)
- Browser-Cache leeren
- ESP32 hat manchmal andere IP wenn Router-Mode aktiv ist — Display zeigt aktuelle IP

---

## Beiträge

Pull Requests willkommen, vor allem für:
- Anbindung weiterer Lap-Timer-Hersteller
- Mehrkanal-Support (mehrere Pilot:innen gleichzeitig)
- Telemetrie-Logging (CSV-Export der Rundenzeiten)

---

## Lizenz

[MIT](LICENSE) — Copyright (c) 2026 Dölf Rütimann

---

## Disclaimer

Privates Hobby-Projekt. Nicht affiliated mit TBS oder Waveshare. Kein kommerzielles Produkt. Nutzung auf eigene Gefahr — insbesondere FPV-Racing-Standards der jeweiligen Region einhalten.
