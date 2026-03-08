/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║           ESP-PowerManager-Pro  v1.0.0                       ║
 * ║      Main Entry Point — ESP_PowerManager_Pro.ino             ║
 * ╠══════════════════════════════════════════════════════════════╣
 * ║  Developer : Farhan                                          ║
 * ║  GitHub    : https://github.com/Gtajisan                     ║
 * ║  Email     : ffjisan804@gmail.com                            ║
 * ║  Platform  : ESP8266 / ESP32                                 ║
 * ║                                                              ║
 * ║  Based on:                                                   ║
 * ║  • espPowerManagement (anbuinfosec)                          ║
 * ║  • FARHAN-Shot-v2 (GazaOS)                                   ║
 * ║                                                              ║
 * ║  FOR ETHICAL / EDUCATIONAL USE ONLY                         ║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Required Libraries (install via Arduino Library Manager):
 *   - ArduinoJson          v6.x
 *   - ESPAsyncWebServer    (me-no-dev)   [optional, using built-in]
 *   - LittleFS             (built-in ESP32/8266)
 *
 * Board support:
 *   ESP32  → esp32 by Espressif Systems >= 2.0
 *   ESP8266 → esp8266 by ESP8266 Community >= 3.0
 */

// ─── Platform includes ─────────────────────────────────────────
#ifdef ESP32
  #include <WiFi.h>
  #include <WebServer.h>
  WebServer server(80);
#else
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
  ESP8266WebServer server(80);
#endif

// ─── Project modules ───────────────────────────────────────────
#include "config.h"
#include "core/power_manager.h"
#include "core/hardware_info.h"
#include "wifi_tools/wifi_scanner.h"
#include "wifi_tools/packet_tools.h"
#include "utils/logger.h"
#include "web/api_routes.h"

// ─── Timing ────────────────────────────────────────────────────
unsigned long lastScanTime    = 0;
unsigned long lastClientTime  = 0;
unsigned long lastStatusTime  = 0;
unsigned long lastLedBlink    = 0;
bool          ledState        = false;

// ─── Print banner ──────────────────────────────────────────────
void printBanner() {
  Serial.println();
  Serial.println(F("╔══════════════════════════════════════════════╗"));
  Serial.println(F("║        ESP-PowerManager-Pro  v1.0.0          ║"));
  Serial.println(F("║                                              ║"));
  Serial.println(F("║  Developer : Farhan                          ║"));
  Serial.println(F("║  GitHub    : github.com/Gtajisan             ║"));
  Serial.println(F("║  Email     : ffjisan804@gmail.com            ║"));
  Serial.println(F("║                                              ║"));
  Serial.println(F("║  ESP32 Security & Power Management Toolkit   ║"));
  Serial.println(F("║  FOR ETHICAL / EDUCATIONAL USE ONLY         ║"));
  Serial.println(F("╚══════════════════════════════════════════════╝"));
  Serial.println();
}

// ─── Setup WiFi AP+STA ─────────────────────────────────────────
void setupWiFi() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CONN);

  IPAddress apIP;
  #ifdef ESP32
    apIP = WiFi.softAPIP();
  #else
    WiFi.softAPConfig(
      IPAddress(192,168,4,1),
      IPAddress(192,168,4,1),
      IPAddress(255,255,255,0)
    );
    apIP = WiFi.softAPIP();
  #endif

  logger.info("WIFI", "AP started: " + String(AP_SSID));
  logger.info("WIFI", "Dashboard: http://" + apIP.toString());
  Serial.printf("[WIFI] SSID: %s  Pass: %s\n", AP_SSID, AP_PASSWORD);
  Serial.printf("[WIFI] Dashboard: http://%s\n", apIP.toString().c_str());
}

// ─── Status LED blink ──────────────────────────────────────────
void blinkLED() {
  unsigned long now = millis();
  uint16_t interval = packetTools.isAttacking() ? 100 :
                      packetTools.isSniffing()  ? 250 : 1000;
  if (now - lastLedBlink >= interval) {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    lastLedBlink = now;
  }
}

// ─── Auto-scan loop ────────────────────────────────────────────
void autoScanLoop() {
  unsigned long now = millis();
  if (now - lastScanTime >= SCAN_INTERVAL_MS) {
    if (!wifiScanner.isScanning() && !packetTools.isAttacking()) {
      wifiScanner.scan();
    }
    lastScanTime = now;
  }
}

// ─── Serial command handler ────────────────────────────────────
void handleSerialCommand() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (cmd == "scan")       { wifiScanner.scan(); wifiScanner.printTable(); }
  else if (cmd == "info")  { hwInfo.printSummary(); }
  else if (cmd == "power") { Serial.println(powerManager.statsToJSON()); }
  else if (cmd == "turbo") { powerManager.setMode(PowerMode::TURBO); }
  else if (cmd == "eco")   { powerManager.setMode(PowerMode::ECO); }
  else if (cmd == "normal"){ powerManager.setMode(PowerMode::NORMAL); }
  else if (cmd == "sniff") { packetTools.startSniffer(1); }
  else if (cmd == "stop")  { packetTools.stopSniffer(); packetTools.stopAttack(); }
  else if (cmd == "logs")  { Serial.println(logger.getRecentJSON(30)); }
  else if (cmd == "help") {
    Serial.println(F("Commands: scan | info | power | turbo | eco | normal | sniff | stop | logs"));
  }
  else if (cmd.length() > 0) {
    Serial.println("[CMD] Unknown: " + cmd + " (type 'help')");
  }
}

// ─── setup() ───────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(200);

  printBanner();

  // Init hardware
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Init modules
  logger.begin();
  hwInfo.begin();
  powerManager.begin();
  wifiScanner.begin();
  packetTools.begin();

  // Setup network
  setupWiFi();

  // Setup web server
  registerRoutes();
  server.begin();
  logger.info("SYS", "Web server started on port 80");

  // Initial scan
  logger.info("SYS", "Running initial WiFi scan...");
  wifiScanner.scan();
  wifiScanner.printTable();

  hwInfo.printSummary();

  logger.info("SYS", String(PROJECT_NAME) + " v" + FIRMWARE_VERSION + " ready!");
  Serial.println(F("\n[SYS] Type 'help' for serial commands\n"));
}

// ─── loop() ────────────────────────────────────────────────────
void loop() {
  server.handleClient();
  powerManager.loop();
  blinkLED();
  autoScanLoop();
  handleSerialCommand();

  // Channel hop if sniffing
  if (packetTools.isSniffing()) {
    packetTools.hopChannel();
  }

  yield();
}
