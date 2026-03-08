/*
 * ESP-PowerManager-Pro — power_manager.h
 * Developer: Farhan | ffjisan804@gmail.com
 */
#pragma once
#include <Arduino.h>
#include "../config.h"

enum class PowerMode : uint8_t {
  ECO         = 0,
  NORMAL      = 1,
  TURBO       = 2,
  MODEM_SLEEP = 3,
  LIGHT_SLEEP = 4,
  DEEP_SLEEP  = 5
};

struct PowerStats {
  PowerMode mode;
  float     batteryVoltage;
  uint8_t   batteryPercent;
  uint16_t  cpuFreqMHz;
  float     estimatedCurrentMA;
  bool      isCharging;
  uint32_t  uptimeSeconds;
  uint32_t  freeHeap;
  uint32_t  totalHeap;
};

class PowerManager {
public:
  void        begin();
  void        loop();
  void        setMode(PowerMode mode);
  PowerMode   getMode() const { return _stats.mode; }
  PowerStats  getStats();
  float       readBatteryVoltage();
  uint8_t     readBatteryPercent();
  String      getModeString() const;
  String      statsToJSON();
  bool        isLowBattery();

private:
  PowerStats  _stats;
  uint32_t    _lastUpdate = 0;
  float       _voltageHistory[10];
  uint8_t     _histIdx = 0;

  void        _updateStats();
  float       _estimateCurrent();
  void        _applyMode(PowerMode mode);
};

extern PowerManager powerManager;
