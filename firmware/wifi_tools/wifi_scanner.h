/*
 * ESP-PowerManager-Pro — wifi_scanner.h
 * Developer: Farhan | ffjisan804@gmail.com
 */
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include "../config.h"

struct NetworkEntry {
  String  ssid;
  String  bssid;
  int8_t  rssi;
  uint8_t channel;
  String  encryption;
  bool    wpsEnabled;
  bool    isHidden;
  String  riskLevel;
  String  vendor;
  uint8_t signalBars;   // 0-4
};

class WiFiScanner {
public:
  void         begin();
  bool         scan();
  int          getCount() const    { return _count; }
  NetworkEntry getNetwork(int i)   { return _networks[i]; }
  String       toJSON();
  String       getSummaryJSON();
  void         printTable();
  bool         isScanning() const  { return _scanning; }
  uint32_t     getLastScanTime()   { return _lastScan; }

private:
  NetworkEntry _networks[MAX_NETWORKS];
  int          _count    = 0;
  bool         _scanning = false;
  uint32_t     _lastScan = 0;

  String  _encryptionString(int type);
  String  _assessRisk(NetworkEntry& net);
  String  _lookupVendor(String bssid);
  uint8_t _rssiToBars(int rssi);
  bool    _detectWPS(int index);
};

extern WiFiScanner wifiScanner;

// ─── OUI Vendor Prefix Table ───────────────────────────────────
static const char* OUI_TABLE[][2] = {
  {"00:50:F2", "Microsoft"}, {"00:1A:11", "Google"},
  {"18:FE:34", "Espressif"}, {"AC:D1:B8", "TP-Link"},
  {"F8:1A:67", "TP-Link"},   {"DC:EF:09", "Huawei"},
  {"CC:08:FB", "Cisco"},      {"00:23:69", "Linksys"},
  {"C0:4A:00", "ASUS"},       {"B0:6E:BF", "D-Link"},
  {"00:26:B6", "Netgear"},    {"A4:2B:B0", "Xiaomi"},
  {"50:8F:4C", "Realtek"},    {"B4:EE:B4", "Motorola"},
  {nullptr, nullptr}
};

inline void WiFiScanner::begin() {
  WiFi.mode(WIFI_AP_STA);
  Serial.println(F("[SCAN] WiFi Scanner initialized"));
}

inline bool WiFiScanner::scan() {
  if (_scanning) return false;
  _scanning = true;
  Serial.println(F("[SCAN] Starting network scan..."));

  WiFi.scanDelete();
  int n = WiFi.scanNetworks(false, true);
  _count = min(n, MAX_NETWORKS);

  for (int i = 0; i < _count; i++) {
    _networks[i].ssid       = WiFi.SSID(i).length() > 0 ? WiFi.SSID(i) : "<hidden>";
    _networks[i].bssid      = WiFi.BSSIDstr(i);
    _networks[i].rssi       = WiFi.RSSI(i);
    _networks[i].channel    = WiFi.channel(i);
    _networks[i].isHidden   = WiFi.SSID(i).length() == 0;
    _networks[i].encryption = _encryptionString(WiFi.encryptionType(i));
    _networks[i].signalBars = _rssiToBars(WiFi.RSSI(i));
    _networks[i].vendor     = _lookupVendor(WiFi.BSSIDstr(i));
    _networks[i].wpsEnabled = _detectWPS(i);
    _networks[i].riskLevel  = _assessRisk(_networks[i]);
  }

  _lastScan = millis();
  _scanning = false;
  Serial.printf("[SCAN] Found %d networks\n", _count);
  return true;
}

inline String WiFiScanner::_encryptionString(int type) {
  #ifdef ESP32
    switch (type) {
      case WIFI_AUTH_OPEN:          return ENC_OPEN;
      case WIFI_AUTH_WEP:           return ENC_WEP;
      case WIFI_AUTH_WPA_PSK:       return ENC_WPA;
      case WIFI_AUTH_WPA2_PSK:      return ENC_WPA2;
      case WIFI_AUTH_WPA_WPA2_PSK:  return "WPA/WPA2";
      case WIFI_AUTH_WPA3_PSK:      return ENC_WPA3;
      default:                       return ENC_UNK;
    }
  #else
    switch (type) {
      case ENC_TYPE_NONE: return ENC_OPEN;
      case ENC_TYPE_WEP:  return ENC_WEP;
      case ENC_TYPE_TKIP: return ENC_WPA;
      case ENC_TYPE_CCMP: return ENC_WPA2;
      default:            return ENC_UNK;
    }
  #endif
}

inline String WiFiScanner::_assessRisk(NetworkEntry& net) {
  if (net.encryption == ENC_OPEN)  return RISK_CRITICAL;
  if (net.encryption == ENC_WEP)   return RISK_HIGH;
  if (net.wpsEnabled)               return RISK_MEDIUM;
  if (net.encryption == ENC_WPA)   return RISK_MEDIUM;
  if (net.encryption == ENC_WPA2)  return RISK_LOW;
  if (net.encryption == ENC_WPA3)  return RISK_SAFE;
  return RISK_LOW;
}

inline String WiFiScanner::_lookupVendor(String bssid) {
  String prefix = bssid.substring(0, 8);
  prefix.toUpperCase();
  for (int i = 0; OUI_TABLE[i][0] != nullptr; i++) {
    if (prefix == String(OUI_TABLE[i][0])) return String(OUI_TABLE[i][1]);
  }
  return "Unknown";
}

inline uint8_t WiFiScanner::_rssiToBars(int rssi) {
  if (rssi >= -50) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  if (rssi >= -85) return 1;
  return 0;
}

inline bool WiFiScanner::_detectWPS(int index) {
  // WPS detection via network name patterns (simplified heuristic)
  String ssid = WiFi.SSID(index);
  ssid.toLowerCase();
  return ssid.indexOf("wps") >= 0 || ssid.startsWith("setup") ||
         ssid.startsWith("dlink") || ssid.startsWith("netgear");
}

inline String WiFiScanner::toJSON() {
  String json = "[";
  for (int i = 0; i < _count; i++) {
    if (i > 0) json += ",";
    char entry[400];
    String bars = "";
    for (int b = 0; b < 4; b++) bars += (b < _networks[i].signalBars) ? "#" : "-";
    snprintf(entry, sizeof(entry),
      "{\"id\":%d,\"ssid\":\"%s\",\"bssid\":\"%s\",\"rssi\":%d,"
      "\"channel\":%d,\"enc\":\"%s\",\"wps\":%s,\"hidden\":%s,"
      "\"risk\":\"%s\",\"vendor\":\"%s\",\"bars\":\"%s\"}",
      i,
      _networks[i].ssid.c_str(),
      _networks[i].bssid.c_str(),
      _networks[i].rssi,
      _networks[i].channel,
      _networks[i].encryption.c_str(),
      _networks[i].wpsEnabled ? "true" : "false",
      _networks[i].isHidden   ? "true" : "false",
      _networks[i].riskLevel.c_str(),
      _networks[i].vendor.c_str(),
      bars.c_str()
    );
    json += String(entry);
  }
  json += "]";
  return json;
}

inline String WiFiScanner::getSummaryJSON() {
  int open=0, wep=0, wpa=0, wpa2=0, wps=0, hidden=0;
  for (int i = 0; i < _count; i++) {
    if (_networks[i].encryption == ENC_OPEN)  open++;
    else if (_networks[i].encryption == ENC_WEP)  wep++;
    else if (_networks[i].encryption == ENC_WPA)  wpa++;
    else wpa2++;
    if (_networks[i].wpsEnabled) wps++;
    if (_networks[i].isHidden)   hidden++;
  }
  char buf[200];
  snprintf(buf, sizeof(buf),
    "{\"total\":%d,\"open\":%d,\"wep\":%d,\"wpa\":%d,"
    "\"wpa2\":%d,\"wps_enabled\":%d,\"hidden\":%d}",
    _count, open, wep, wpa, wpa2, wps, hidden);
  return String(buf);
}

inline void WiFiScanner::printTable() {
  Serial.println(F("┌──┬──────────────────────┬───────────────────┬─────┬────┬───────┬────────┐"));
  Serial.println(F("│# │ SSID                 │ BSSID             │ dBm │ Ch │ ENC   │ RISK   │"));
  Serial.println(F("├──┼──────────────────────┼───────────────────┼─────┼────┼───────┼────────┤"));
  for (int i = 0; i < _count; i++) {
    Serial.printf("│%2d│ %-20s │ %s │ %4d│ %2d │ %-5s │ %-6s │\n",
      i,
      _networks[i].ssid.substring(0,20).c_str(),
      _networks[i].bssid.c_str(),
      _networks[i].rssi,
      _networks[i].channel,
      _networks[i].encryption.c_str(),
      _networks[i].riskLevel.c_str()
    );
  }
  Serial.println(F("└──┴──────────────────────┴───────────────────┴─────┴────┴───────┴────────┘"));
}

WiFiScanner wifiScanner;
