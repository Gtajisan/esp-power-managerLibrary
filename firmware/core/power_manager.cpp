/*
 * ESP-PowerManager-Pro — power_manager.cpp
 * Developer: Farhan | ffjisan804@gmail.com
 */
#include "power_manager.h"
#ifdef ESP32
  #include <esp_sleep.h>
  #include <esp_wifi.h>
#endif

PowerManager powerManager;

void PowerManager::begin() {
  memset(&_stats, 0, sizeof(_stats));
  _stats.mode = PowerMode::NORMAL;
  #ifdef ESP32
    _stats.cpuFreqMHz = getCpuFrequencyMhz();
    _stats.totalHeap  = ESP.getHeapSize();
  #else
    _stats.cpuFreqMHz = system_get_cpu_freq();
    _stats.totalHeap  = 80000;
  #endif
  analogReadResolution(12);
  _updateStats();
  Serial.println(F("[PWR] Power Manager initialized"));
}

void PowerManager::loop() {
  uint32_t now = millis();
  if (now - _lastUpdate >= STATS_INTERVAL_MS) {
    _updateStats();
    _lastUpdate = now;
    if (isLowBattery()) {
      Serial.println(F("[PWR] WARNING: Low battery detected!"));
      if (_stats.batteryPercent < 5) setMode(PowerMode::MODEM_SLEEP);
    }
  }
}

void PowerManager::setMode(PowerMode mode) {
  _applyMode(mode);
  _stats.mode = mode;
  Serial.printf("[PWR] Mode set to: %s\n", getModeString().c_str());
}

void PowerManager::_applyMode(PowerMode mode) {
  switch (mode) {
    case PowerMode::ECO:
      #ifdef ESP32
        setCpuFrequencyMhz(CPU_FREQ_ECO);
      #else
        system_update_cpu_freq(CPU_FREQ_ECO);
      #endif
      WiFi.setSleep(true);
      _stats.cpuFreqMHz = CPU_FREQ_ECO;
      break;

    case PowerMode::NORMAL:
      #ifdef ESP32
        setCpuFrequencyMhz(CPU_FREQ_NORMAL);
      #else
        system_update_cpu_freq(CPU_FREQ_NORMAL);
      #endif
      WiFi.setSleep(false);
      _stats.cpuFreqMHz = CPU_FREQ_NORMAL;
      break;

    case PowerMode::TURBO:
      #ifdef ESP32
        setCpuFrequencyMhz(CPU_FREQ_TURBO);
      #else
        system_update_cpu_freq(CPU_FREQ_NORMAL);
      #endif
      WiFi.setSleep(false);
      _stats.cpuFreqMHz = CPU_FREQ_TURBO;
      break;

    case PowerMode::MODEM_SLEEP:
      #ifdef ESP32
        esp_wifi_set_ps(WIFI_PS_MAX_MODEM);
      #else
        wifi_set_sleep_type(MODEM_SLEEP_T);
      #endif
      break;

    case PowerMode::LIGHT_SLEEP:
      #ifdef ESP32
        esp_sleep_enable_timer_wakeup(LIGHT_SLEEP_US);
        esp_light_sleep_start();
      #else
        wifi_set_sleep_type(LIGHT_SLEEP_T);
      #endif
      break;

    case PowerMode::DEEP_SLEEP:
      #ifdef ESP32
        esp_deep_sleep(DEEP_SLEEP_SECS * 1000000ULL);
      #else
        ESP.deepSleep(DEEP_SLEEP_SECS * 1e6);
      #endif
      break;
  }
}

PowerStats PowerManager::getStats() {
  _updateStats();
  return _stats;
}

float PowerManager::readBatteryVoltage() {
  int raw = analogRead(BATTERY_PIN);
  #ifdef ESP32
    float v = (raw / 4095.0f) * 3.3f * BATTERY_DIVIDER;
  #else
    float v = (raw / 1023.0f) * 3.3f * BATTERY_DIVIDER;
  #endif
  _voltageHistory[_histIdx++ % 10] = v;
  float avg = 0;
  for (int i = 0; i < 10; i++) avg += _voltageHistory[i];
  return avg / 10.0f;
}

uint8_t PowerManager::readBatteryPercent() {
  float v = readBatteryVoltage();
  if (v >= BATTERY_MAX_V) return 100;
  if (v <= BATTERY_MIN_V) return 0;
  return (uint8_t)(((v - BATTERY_MIN_V) / (BATTERY_MAX_V - BATTERY_MIN_V)) * 100.0f);
}

void PowerManager::_updateStats() {
  _stats.batteryVoltage   = readBatteryVoltage();
  _stats.batteryPercent   = readBatteryPercent();
  _stats.uptimeSeconds    = millis() / 1000;
  _stats.freeHeap         = ESP.getFreeHeap();
  _stats.estimatedCurrentMA = _estimateCurrent();
}

float PowerManager::_estimateCurrent() {
  switch (_stats.mode) {
    case PowerMode::ECO:         return 20.0f;
    case PowerMode::NORMAL:      return 80.0f;
    case PowerMode::TURBO:       return 160.0f;
    case PowerMode::MODEM_SLEEP: return 15.0f;
    case PowerMode::LIGHT_SLEEP: return 1.0f;
    case PowerMode::DEEP_SLEEP:  return 0.01f;
    default:                     return 80.0f;
  }
}

bool PowerManager::isLowBattery() {
  return _stats.batteryPercent < LOW_BATTERY_THRESH;
}

String PowerManager::getModeString() const {
  switch (_stats.mode) {
    case PowerMode::ECO:         return "ECO";
    case PowerMode::NORMAL:      return "NORMAL";
    case PowerMode::TURBO:       return "TURBO";
    case PowerMode::MODEM_SLEEP: return "MODEM_SLEEP";
    case PowerMode::LIGHT_SLEEP: return "LIGHT_SLEEP";
    case PowerMode::DEEP_SLEEP:  return "DEEP_SLEEP";
    default:                     return "UNKNOWN";
  }
}

String PowerManager::statsToJSON() {
  char buf[512];
  snprintf(buf, sizeof(buf),
    "{\"mode\":\"%s\",\"battery_v\":%.2f,\"battery_pct\":%d,"
    "\"cpu_mhz\":%d,\"current_ma\":%.1f,\"uptime\":%lu,"
    "\"free_heap\":%lu,\"total_heap\":%lu,\"low_battery\":%s}",
    getModeString().c_str(),
    _stats.batteryVoltage,
    _stats.batteryPercent,
    _stats.cpuFreqMHz,
    _stats.estimatedCurrentMA,
    _stats.uptimeSeconds,
    _stats.freeHeap,
    _stats.totalHeap,
    isLowBattery() ? "true" : "false"
  );
  return String(buf);
}
