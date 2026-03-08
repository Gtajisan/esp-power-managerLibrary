/*
 * ESP-PowerManager-Pro — hardware_info.h/.cpp
 * Developer: Farhan | ffjisan804@gmail.com
 */
#pragma once
#include <Arduino.h>
#include "../config.h"

struct HardwareInfo {
  String  platform;
  String  chipModel;
  uint8_t chipCores;
  uint32_t chipRevision;
  uint32_t flashSize;
  uint32_t flashSpeed;
  uint32_t ramSize;
  uint32_t freeRam;
  String  macAddress;
  String  sdkVersion;
  uint32_t cpuFreqMHz;
  float   temperature;
};

class HardwareInfoManager {
public:
  void         begin();
  HardwareInfo getInfo();
  String       toJSON();
  void         printSummary();
  float        readTemperature();
  String       getMacAddress();

private:
  HardwareInfo _info;
  void         _populate();
};

extern HardwareInfoManager hwInfo;

// ── Implementation ─────────────────────────────────────────────
inline void HardwareInfoManager::begin() {
  _populate();
  Serial.println(F("[HW] Hardware Info Manager initialized"));
}

inline void HardwareInfoManager::_populate() {
  #ifdef ESP32
    _info.platform     = "ESP32";
    _info.chipModel    = ESP.getChipModel();
    _info.chipCores    = ESP.getChipCores();
    _info.chipRevision = ESP.getChipRevision();
    _info.cpuFreqMHz   = getCpuFrequencyMhz();
    _info.ramSize      = ESP.getHeapSize();
    _info.freeRam      = ESP.getFreeHeap();
    _info.temperature  = readTemperature();
  #else
    _info.platform     = "ESP8266";
    _info.chipModel    = "ESP8266";
    _info.chipCores    = 1;
    _info.chipRevision = ESP.getChipId();
    _info.cpuFreqMHz   = system_get_cpu_freq();
    _info.ramSize      = 80000;
    _info.freeRam      = ESP.getFreeHeap();
    _info.temperature  = 0.0f;
  #endif
  _info.flashSize    = ESP.getFlashChipSize();
  _info.flashSpeed   = ESP.getFlashChipSpeed();
  _info.sdkVersion   = ESP.getSdkVersion();
  _info.macAddress   = getMacAddress();
}

inline float HardwareInfoManager::readTemperature() {
  #ifdef ESP32
    return temperatureRead();
  #else
    return system_get_free_heap_size() > 0 ? 45.0f : 0.0f;
  #endif
}

inline String HardwareInfoManager::getMacAddress() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
    mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

inline HardwareInfo HardwareInfoManager::getInfo() {
  _populate();
  return _info;
}

inline String HardwareInfoManager::toJSON() {
  _populate();
  char buf[600];
  snprintf(buf, sizeof(buf),
    "{\"platform\":\"%s\",\"chip\":\"%s\",\"cores\":%d,"
    "\"revision\":%lu,\"cpu_mhz\":%lu,\"flash_size\":%lu,"
    "\"ram_size\":%lu,\"free_ram\":%lu,\"mac\":\"%s\","
    "\"sdk\":\"%s\",\"temp\":%.1f}",
    _info.platform.c_str(),
    _info.chipModel.c_str(),
    _info.chipCores,
    (unsigned long)_info.chipRevision,
    (unsigned long)_info.cpuFreqMHz,
    (unsigned long)_info.flashSize,
    (unsigned long)_info.ramSize,
    (unsigned long)_info.freeRam,
    _info.macAddress.c_str(),
    _info.sdkVersion.c_str(),
    _info.temperature
  );
  return String(buf);
}

inline void HardwareInfoManager::printSummary() {
  _populate();
  Serial.println(F("┌─── Hardware Summary ───────────────────┐"));
  Serial.printf("│ Platform   : %s\n", _info.platform.c_str());
  Serial.printf("│ Chip       : %s\n", _info.chipModel.c_str());
  Serial.printf("│ CPU Freq   : %lu MHz\n", (unsigned long)_info.cpuFreqMHz);
  Serial.printf("│ Flash      : %lu KB\n", (unsigned long)(_info.flashSize/1024));
  Serial.printf("│ Free RAM   : %lu KB\n", (unsigned long)(_info.freeRam/1024));
  Serial.printf("│ MAC        : %s\n", _info.macAddress.c_str());
  Serial.printf("│ SDK        : %s\n", _info.sdkVersion.c_str());
  #ifdef ESP32
  Serial.printf("│ Temp       : %.1f°C\n", _info.temperature);
  #endif
  Serial.println(F("└────────────────────────────────────────┘"));
}

HardwareInfoManager hwInfo;
