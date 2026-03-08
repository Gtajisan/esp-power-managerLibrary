/*
 * ESP-PowerManager-Pro — api_routes.h
 * Developer: Farhan | ffjisan804@gmail.com
 */
#pragma once
#include <Arduino.h>
#include "../config.h"
#include "../core/power_manager.h"
#include "../core/hardware_info.h"
#include "../wifi_tools/wifi_scanner.h"
#include "../wifi_tools/packet_tools.h"
#include "../utils/logger.h"
#include "dashboard_ui.h"

#ifdef ESP32
  #include <WebServer.h>
  extern WebServer server;
#else
  #include <ESP8266WebServer.h>
  extern ESP8266WebServer server;
#endif

// ── Auth check ─────────────────────────────────────────────────
inline bool checkAuth() {
  if (server.hasHeader("X-Token")) {
    return server.header("X-Token") == API_TOKEN;
  }
  return false;
}

inline void sendCORS() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type,X-Token");
}

inline void handleOptions() {
  sendCORS();
  server.send(204);
}

// ── Route Handlers ─────────────────────────────────────────────
inline void handleRoot() {
  sendCORS();
  server.send_P(200, "text/html", DASHBOARD_HTML);
}

inline void handleHealth() {
  sendCORS();
  char buf[128];
  snprintf(buf, sizeof(buf),
    "{\"status\":\"ok\",\"version\":\"%s\",\"platform\":\"%s\"}",
    FIRMWARE_VERSION, PLATFORM);
  server.send(200, "application/json", buf);
}

inline void handleApiInfo() {
  sendCORS();
  auto hw  = hwInfo.getInfo();
  auto pwr = powerManager.getStats();
  char buf[800];
  snprintf(buf, sizeof(buf),
    "{\"project\":\"%s\",\"version\":\"%s\",\"developer\":\"%s\","
    "\"email\":\"%s\",\"platform\":\"%s\",\"chip\":\"%s\","
    "\"cores\":%d,\"cpu_mhz\":%d,\"mac\":\"%s\","
    "\"flash_kb\":%lu,\"sdk\":\"%s\",\"temp\":%.1f,"
    "\"free_heap\":%lu,\"total_heap\":%lu,"
    "\"networks\":%d,\"clients\":%d,\"uptime\":%lu}",
    PROJECT_NAME, FIRMWARE_VERSION, DEV_NAME, DEV_EMAIL,
    hw.platform.c_str(), hw.chipModel.c_str(),
    hw.chipCores, hw.cpuFreqMHz, hw.macAddress.c_str(),
    (unsigned long)(hw.flashSize/1024), hw.sdkVersion.c_str(),
    hw.temperature,
    (unsigned long)pwr.freeHeap, (unsigned long)pwr.totalHeap,
    wifiScanner.getCount(), 0,
    (unsigned long)pwr.uptimeSeconds
  );
  server.send(200, "application/json", buf);
}

inline void handleApiPower() {
  sendCORS();
  server.send(200, "application/json", powerManager.statsToJSON());
}

inline void handleApiPowerMode() {
  sendCORS();
  if (!checkAuth()) { server.send(401, "application/json", "{\"error\":\"Unauthorized\"}"); return; }
  if (server.method() == HTTP_POST && server.hasArg("plain")) {
    String body = server.arg("plain");
    String mode = "";
    int idx = body.indexOf("\"mode\":");
    if (idx >= 0) {
      int s = body.indexOf('"', idx+7) + 1;
      int e = body.indexOf('"', s);
      mode = body.substring(s, e);
    }
    if      (mode == "ECO")         powerManager.setMode(PowerMode::ECO);
    else if (mode == "NORMAL")      powerManager.setMode(PowerMode::NORMAL);
    else if (mode == "TURBO")       powerManager.setMode(PowerMode::TURBO);
    else if (mode == "MODEM_SLEEP") powerManager.setMode(PowerMode::MODEM_SLEEP);
    else if (mode == "LIGHT_SLEEP") powerManager.setMode(PowerMode::LIGHT_SLEEP);
    else if (mode == "DEEP_SLEEP")  powerManager.setMode(PowerMode::DEEP_SLEEP);
    else { server.send(400, "application/json", "{\"error\":\"Unknown mode\"}"); return; }

    logger.attack("API", "Power mode changed to: " + mode);
    server.send(200, "application/json", powerManager.statsToJSON());
  } else {
    server.send(405, "application/json", "{\"error\":\"POST required\"}");
  }
}

inline void handleApiWifiScan() {
  sendCORS();
  logger.info("API", "WiFi scan triggered");
  wifiScanner.scan();
  server.send(200, "application/json", wifiScanner.toJSON());
}

inline void handleApiWifiClients() {
  sendCORS();
  server.send(200, "application/json", "{\"clients\":[],\"count\":0}");
}

inline void handleApiPackets() {
  sendCORS();
  server.send(200, "application/json", packetTools.statsToJSON());
}

inline void handleApiSnifferStart() {
  sendCORS();
  if (!checkAuth()) { server.send(401, "application/json", "{\"error\":\"Unauthorized\"}"); return; }
  uint8_t ch = 1;
  if (server.hasArg("plain")) {
    String b = server.arg("plain");
    int i = b.indexOf("\"channel\":");
    if (i >= 0) ch = b.substring(i+10).toInt();
  }
  packetTools.startSniffer(ch);
  logger.attack("API", "Sniffer started on channel " + String(ch));
  server.send(200, "application/json", "{\"status\":\"started\"}");
}

inline void handleApiSnifferStop() {
  sendCORS();
  packetTools.stopSniffer();
  server.send(200, "application/json", "{\"status\":\"stopped\"}");
}

inline void handleApiDeauth() {
  sendCORS();
  if (!checkAuth()) { server.send(401, "application/json", "{\"error\":\"Unauthorized\"}"); return; }
  if (server.method() != HTTP_POST || !server.hasArg("plain")) {
    server.send(405, "application/json", "{\"error\":\"POST required\"}"); return;
  }
  String body = server.arg("plain");
  // Parse bssid
  AttackTarget tgt;
  int bi = body.indexOf("\"bssid\":");
  if (bi < 0) { server.send(400, "application/json", "{\"error\":\"Missing bssid\"}"); return; }
  int bs = body.indexOf('"', bi+8)+1, be = body.indexOf('"', bs);
  String bssid = body.substring(bs, be);
  int ci = body.indexOf("\"channel\":");
  tgt.channel = (ci >= 0) ? body.substring(ci+10).toInt() : 6;
  int counti = body.indexOf("\"count\":");
  int count  = (counti >= 0) ? body.substring(counti+8).toInt() : 100;
  tgt.broadcastMode = true;

  // Parse MAC
  sscanf(bssid.c_str(), "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
    &tgt.bssid[0],&tgt.bssid[1],&tgt.bssid[2],
    &tgt.bssid[3],&tgt.bssid[4],&tgt.bssid[5]);

  logger.attack("PENTEST", "Deauth sent to " + bssid + " ch" + String(tgt.channel));
  bool ok = packetTools.sendDeauth(tgt, count);
  server.send(200, "application/json",
    ok ? "{\"status\":\"sent\"}" : "{\"status\":\"unsupported\"}");
}

inline void handleApiBeacon() {
  sendCORS();
  if (!checkAuth()) { server.send(401, "application/json", "{\"error\":\"Unauthorized\"}"); return; }
  if (server.method() != HTTP_POST || !server.hasArg("plain")) {
    server.send(405, "application/json", "{\"error\":\"POST required\"}"); return;
  }
  String body = server.arg("plain");
  int si = body.indexOf("\"ssid\":");
  String ssid = "TestNet";
  if (si >= 0) { int ss=body.indexOf('"',si+7)+1; ssid=body.substring(ss,body.indexOf('"',ss)); }
  int chi = body.indexOf("\"channel\":");
  uint8_t ch = (chi >= 0) ? body.substring(chi+10).toInt() : 6;
  int counti = body.indexOf("\"count\":");
  int count  = (counti >= 0) ? body.substring(counti+8).toInt() : 50;

  logger.attack("PENTEST", "Beacon flood: " + ssid + " ch" + String(ch));
  bool ok = packetTools.sendBeaconFlood(ssid, ch, count);
  server.send(200, "application/json", ok ? "{\"status\":\"sent\"}" : "{\"status\":\"unsupported\"}");
}

inline void handleApiAttackStop() {
  sendCORS();
  packetTools.stopAttack();
  logger.info("API", "Attack stopped by user");
  server.send(200, "application/json", "{\"status\":\"stopped\"}");
}

inline void handleApiLogs() {
  sendCORS();
  server.send(200, "application/json", logger.getRecentJSON(80));
}

inline void handleApiLogsClear() {
  sendCORS();
  logger.clearLogs();
  server.send(200, "application/json", "{\"status\":\"cleared\"}");
}

inline void handleNotFound() {
  sendCORS();
  server.send(404, "application/json", "{\"error\":\"Not found\"}");
}

// ── Register all routes ────────────────────────────────────────
inline void registerRoutes() {
  server.on("/",                  HTTP_GET,    handleRoot);
  server.on("/health",            HTTP_GET,    handleHealth);
  server.on("/api/info",          HTTP_GET,    handleApiInfo);
  server.on("/api/power",         HTTP_GET,    handleApiPower);
  server.on("/api/power/mode",    HTTP_POST,   handleApiPowerMode);
  server.on("/api/wifi/scan",     HTTP_GET,    handleApiWifiScan);
  server.on("/api/wifi/clients",  HTTP_GET,    handleApiWifiClients);
  server.on("/api/wifi/packets",  HTTP_GET,    handleApiPackets);
  server.on("/api/sniffer/start", HTTP_POST,   handleApiSnifferStart);
  server.on("/api/sniffer/stop",  HTTP_POST,   handleApiSnifferStop);
  server.on("/api/attack/deauth", HTTP_POST,   handleApiDeauth);
  server.on("/api/attack/beacon", HTTP_POST,   handleApiBeacon);
  server.on("/api/attack/stop",   HTTP_POST,   handleApiAttackStop);
  server.on("/api/logs",          HTTP_GET,    handleApiLogs);
  server.on("/api/logs/clear",    HTTP_POST,   handleApiLogsClear);
  server.onNotFound(handleNotFound);
  server.collectHeaders("X-Token");
  Serial.println(F("[API] All routes registered"));
}
