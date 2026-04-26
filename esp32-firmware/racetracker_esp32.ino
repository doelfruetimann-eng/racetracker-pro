/*
 * TBS RaceTracker Pro — ESP32-C6 Firmware
 * Board: Waveshare ESP32-C6 1.47" Display (172x320, ST7789)
 *
 * Features:
 *   - BLE 4.0/5.0 connection to TBS RaceTracker
 *   - Live lap timer on 1.47" display
 *   - Trend arrows (green=faster, red=slower)
 *   - WiFi AP with WebSocket for web app streaming
 *   - RGB LED feedback
 *
 * Libraries needed:
 *   - TFT_eSPI (configure User_Setup for ST7789 172x320)
 *   - ArduinoJson
 *   - WebSockets (by Markus Sattler)
 *   - NimBLE-Arduino (recommended for BLE 4.0 compat)
 */

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <TFT_eSPI.h>
#include <ArduinoJson.h>
#include <NimBLEDevice.h>

// ===== CONFIG =====
#define WIFI_SSID     "RaceTracker-Pro"
#define WIFI_PASS     "fpvracing"
#define WS_PORT       81
#define HTTP_PORT     80
#define RGB_PIN       8    // ESP32-C6 onboard RGB LED

// Display
TFT_eSPI tft = TFT_eSPI();
#define TFT_W 172
#define TFT_H 320

// Colors (16-bit 565)
#define C_BG       0x0009  // #05081a approx
#define C_CARD     0x1082
#define C_ACCENT   0x07FF  // Cyan
#define C_GREEN    0x07E6  // #00e676
#define C_RED      0xF926  // #ff5252
#define C_GOLD     0xFEA0  // #ffd740
#define C_TEXT     0xE73C  // #e8eaf6
#define C_DIM      0x7BEF

// Server
WebServer http(HTTP_PORT);
WebSocketsServer ws(WS_PORT);

// BLE
static NimBLEClient* bleClient = nullptr;
static bool bleConnected = false;
static NimBLEAdvertisedDevice* trackerDevice = nullptr;
static bool scanning = false;

// Race data
struct Lap { uint32_t timeMs; int32_t delta; uint8_t num; };
Lap laps[200];
uint8_t lapCount = 0;
uint32_t bestTime = 0;
uint32_t avgTime = 0;
unsigned long raceStartMs = 0;
bool raceActive = false;

// Screen states
enum Screen { BOOT, SCAN, RACE };
Screen currentScreen = BOOT;
unsigned long lastDisplayUpdate = 0;

// ===== BLE CALLBACKS =====
class TrackerCallbacks : public NimBLEClientCallbacks {
  void onConnect(NimBLEClient* client) {
    bleConnected = true;
    Serial.println("BLE connected!");
    setRGB(0, 255, 0); // Green
  }
  void onDisconnect(NimBLEClient* client, int reason) {
    bleConnected = false;
    Serial.println("BLE disconnected");
    setRGB(255, 0, 0); // Red
  }
};

// Notification callback for lap data
void onLapNotify(NimBLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool isNotify) {
  if (len >= 4 && raceActive) {
    uint32_t lapMs = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);

    // Sanity check: 5s - 300s
    if (lapMs >= 5000 && lapMs <= 300000) {
      recordLap(lapMs);

      // Send to web clients via WebSocket
      JsonDocument doc;
      doc["type"] = "lap";
      doc["num"] = lapCount;
      doc["time"] = lapMs;
      doc["delta"] = laps[lapCount-1].delta;
      doc["best"] = bestTime;
      doc["avg"] = avgTime;
      String json;
      serializeJson(doc, json);
      ws.broadcastTXT(json);
    }
  }
}

class ScanCallbacks : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* device) {
    Serial.printf("Found: %s RSSI:%d\n", device->getName().c_str(), device->getRSSI());
    // TBS RaceTracker uses random animal names or may have no name
    // Accept any device with strong enough signal
    if (device->getRSSI() > -70) {
      trackerDevice = new NimBLEAdvertisedDevice(*device);
    }
  }
};

// ===== RGB LED =====
void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  #ifdef RGB_PIN
  neopixelWrite(RGB_PIN, r, g, b);
  #endif
}

// ===== RACE LOGIC =====
void recordLap(uint32_t timeMs) {
  if (lapCount >= 200) return;

  Lap& l = laps[lapCount];
  l.timeMs = timeMs;
  l.num = lapCount + 1;
  l.delta = lapCount > 0 ? (int32_t)timeMs - (int32_t)laps[lapCount-1].timeMs : 0;

  // Update stats
  if (bestTime == 0 || timeMs < bestTime) bestTime = timeMs;
  uint32_t sum = 0;
  for (int i = 0; i <= lapCount; i++) sum += laps[i].timeMs;
  avgTime = sum / (lapCount + 1);

  lapCount++;
  raceStartMs = millis();

  // LED feedback
  if (lapCount > 1) {
    if (l.delta < 0) setRGB(0, 255, 0);  // Faster = green
    else setRGB(255, 0, 0);                // Slower = red
  } else {
    setRGB(0, 200, 255); // First lap = cyan
  }

  drawRaceScreen();
}

// ===== DISPLAY =====
void formatTime(uint32_t ms, char* buf) {
  uint8_t min = ms / 60000;
  uint8_t sec = (ms % 60000) / 1000;
  uint16_t mil = ms % 1000;
  sprintf(buf, "%02d:%02d.%03d", min, sec, mil);
}

void drawBootScreen() {
  tft.fillScreen(C_BG);
  tft.setTextColor(C_ACCENT);
  tft.setTextSize(2);
  tft.setCursor(20, 40);
  tft.print("RACETRACKER");
  tft.setTextSize(1);
  tft.setTextColor(C_DIM);
  tft.setCursor(50, 70);
  tft.print("PRO v1.0");

  tft.setTextColor(C_TEXT);
  tft.setCursor(10, 120);
  tft.printf("WiFi: %s", WIFI_SSID);
  tft.setCursor(10, 140);
  tft.printf("Pass: %s", WIFI_PASS);
  tft.setCursor(10, 170);
  tft.setTextColor(C_GOLD);
  tft.print("http://192.168.4.1");

  tft.setTextColor(C_DIM);
  tft.setCursor(10, 210);
  tft.print("Suche Tracker...");
}

void drawScanScreen() {
  tft.fillScreen(C_BG);
  tft.setTextColor(C_ACCENT);
  tft.setTextSize(2);
  tft.setCursor(30, 30);
  tft.print("BLE SCAN");

  // Animated radar circle
  static uint8_t radarAngle = 0;
  tft.drawCircle(86, 160, 40 + (radarAngle % 20), C_ACCENT);
  tft.fillCircle(86, 160, 5, C_GREEN);
  radarAngle += 5;

  tft.setTextColor(C_DIM);
  tft.setTextSize(1);
  tft.setCursor(10, 260);
  tft.print("Tracker einschalten...");
  tft.setCursor(10, 280);
  tft.printf("IP: 192.168.4.1");
}

void drawRaceScreen() {
  tft.fillScreen(C_BG);

  // Current timer
  char timeBuf[16];
  uint32_t elapsed = raceActive ? (millis() - raceStartMs) : 0;
  formatTime(elapsed, timeBuf);

  tft.setTextColor(C_TEXT);
  tft.setTextSize(3);
  tft.setCursor(5, 10);
  tft.print(timeBuf);

  // Trend arrow + delta
  if (lapCount > 1) {
    Lap& last = laps[lapCount-1];
    bool faster = last.delta < 0;
    uint16_t arrowColor = faster ? C_GREEN : C_RED;

    tft.setTextColor(arrowColor);
    tft.setTextSize(4);
    tft.setCursor(60, 50);
    tft.print(faster ? "V" : "^");  // Arrow

    tft.setTextSize(2);
    tft.setCursor(10, 90);
    char deltaBuf[16];
    float deltaSec = last.delta / 1000.0f;
    sprintf(deltaBuf, "%+.3fs", deltaSec);
    tft.print(deltaBuf);
  }

  // Stats bar
  tft.drawFastHLine(0, 120, TFT_W, C_CARD);
  tft.setTextSize(1);
  tft.setTextColor(C_DIM);
  tft.setCursor(5, 128);
  tft.printf("RND:%d", lapCount);

  char bestBuf[16];
  if (bestTime > 0) formatTime(bestTime, bestBuf); else strcpy(bestBuf, "--:--");
  tft.setCursor(60, 128);
  tft.setTextColor(C_GREEN);
  tft.printf("BEST:%s", bestBuf);

  // Last 5 laps
  tft.drawFastHLine(0, 142, TFT_W, C_CARD);
  int startIdx = lapCount > 5 ? lapCount - 5 : 0;
  int y = 148;
  for (int i = lapCount - 1; i >= startIdx && i >= 0; i--) {
    char lapBuf[16];
    formatTime(laps[i].timeMs, lapBuf);

    bool faster = i > 0 && laps[i].delta < 0;
    uint16_t col = i == 0 ? C_ACCENT : (faster ? C_GREEN : C_RED);

    tft.setTextColor(col);
    tft.setCursor(5, y);
    tft.printf("#%d %s", laps[i].num, lapBuf);

    // Bar
    uint16_t barW = map(laps[i].timeMs, bestTime, bestTime * 2, 10, TFT_W - 20);
    barW = constrain(barW, 10, TFT_W - 20);
    tft.fillRect(5, y + 12, barW, 3, col);

    y += 20;
  }

  // Connection status
  tft.setTextColor(bleConnected ? C_GREEN : C_RED);
  tft.setCursor(5, TFT_H - 15);
  tft.print(bleConnected ? "BLE OK" : "BLE --");
}

// ===== WEB SERVER =====
void handleRoot() {
  // Serve the web app (minimal redirect)
  http.send(200, "text/html",
    "<!DOCTYPE html><html><head><meta charset='utf-8'>"
    "<meta http-equiv='refresh' content='0;url=http://192.168.4.1:81'>"
    "</head><body><p>Lade RaceTracker...</p></body></html>");
}

void handleStatus() {
  JsonDocument doc;
  doc["connected"] = bleConnected;
  doc["laps"] = lapCount;
  doc["best"] = bestTime;
  doc["avg"] = avgTime;
  doc["racing"] = raceActive;
  String json;
  serializeJson(doc, json);
  http.send(200, "application/json", json);
}

void wsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t len) {
  switch(type) {
    case WStype_CONNECTED:
      Serial.printf("WS Client %u connected\n", num);
      break;
    case WStype_TEXT: {
      // Commands from web app
      String msg = String((char*)payload);
      if (msg == "start") { raceActive = true; raceStartMs = millis(); lapCount = 0; bestTime = 0; }
      if (msg == "stop") { raceActive = false; }
      break;
    }
    default: break;
  }
}

// ===== BLE CONNECT =====
void connectTracker() {
  if (!trackerDevice || bleConnected) return;

  Serial.printf("Connecting to: %s\n", trackerDevice->getName().c_str());

  bleClient = NimBLEDevice::createClient();
  bleClient->setClientCallbacks(new TrackerCallbacks());

  if (!bleClient->connect(trackerDevice)) {
    Serial.println("Connect failed");
    setRGB(255, 50, 0);
    return;
  }

  // Discover services
  auto services = bleClient->getServices(true);
  for (auto& svc : *services) {
    Serial.printf("Service: %s\n", svc->getUUID().toString().c_str());
    auto chars = svc->getCharacteristics(true);
    for (auto& chr : *chars) {
      Serial.printf("  Char: %s props:%d\n", chr->getUUID().toString().c_str(), chr->getProperties());
      if (chr->canNotify()) {
        chr->subscribe(true, onLapNotify);
        Serial.println("  -> Subscribed to notifications");
      }
    }
  }

  currentScreen = RACE;
  raceActive = true;
  raceStartMs = millis();
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TBS RaceTracker Pro ===");

  // RGB LED
  setRGB(0, 0, 255); // Blue = booting

  // Display
  tft.init();
  tft.setRotation(0); // Portrait
  tft.fillScreen(C_BG);

  // WiFi AP
  WiFi.softAP(WIFI_SSID, WIFI_PASS);
  Serial.printf("WiFi AP: %s @ %s\n", WIFI_SSID, WiFi.softAPIP().toString().c_str());

  // HTTP
  http.on("/", handleRoot);
  http.on("/status", handleStatus);
  http.begin();

  // WebSocket
  ws.begin();
  ws.onEvent(wsEvent);

  // BLE
  NimBLEDevice::init("RaceTracker-Pro");
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);

  // Draw boot screen
  currentScreen = BOOT;
  drawBootScreen();
  delay(2000);

  // Start BLE scan
  currentScreen = SCAN;
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(new ScanCallbacks());
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
  scan->start(10, false); // 10 seconds
  scanning = true;

  setRGB(255, 100, 0); // Orange = scanning
  Serial.println("BLE scanning...");
}

// ===== LOOP =====
void loop() {
  http.handleClient();
  ws.loop();

  // Check if scan found something
  if (scanning && trackerDevice && !bleConnected) {
    scanning = false;
    connectTracker();
  }

  // Restart scan if nothing found
  if (scanning && !trackerDevice) {
    NimBLEScan* scan = NimBLEDevice::getScan();
    if (!scan->isScanning()) {
      scan->start(10, false);
    }
  }

  // Update display
  if (millis() - lastDisplayUpdate > 100) { // 10fps
    lastDisplayUpdate = millis();
    switch (currentScreen) {
      case BOOT: break;
      case SCAN: drawScanScreen(); break;
      case RACE: drawRaceScreen(); break;
    }
  }
}
