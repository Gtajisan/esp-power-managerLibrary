/*
 * ESP-PowerManager-Pro — logger.h
 * Developer: Farhan | ffjisan804@gmail.com
 */
#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include "../config.h"

enum class LogLevel : uint8_t { DEBUG=0, INFO=1, WARN=2, ERROR=3, ATTACK=4 };

struct LogEntry {
  uint32_t  timestamp;
  LogLevel  level;
  String    tag;
  String    message;
};

class Logger {
public:
  void   begin();
  void   log(LogLevel lvl, const String& tag, const String& msg);
  void   debug(const String& tag, const String& msg) { log(LogLevel::DEBUG, tag, msg); }
  void   info (const String& tag, const String& msg) { log(LogLevel::INFO,  tag, msg); }
  void   warn (const String& tag, const String& msg) { log(LogLevel::WARN,  tag, msg); }
  void   error(const String& tag, const String& msg) { log(LogLevel::ERROR, tag, msg); }
  void   attack(const String& tag, const String& msg){ log(LogLevel::ATTACK,tag, msg); }
  String getRecentJSON(int limit = 50);
  void   clearLogs();

private:
  LogEntry  _buffer[MAX_LOG_LINES];
  int       _head = 0;
  int       _count = 0;
  bool      _fsReady = false;

  String    _levelStr(LogLevel l);
  void      _writeFS(const String& line);
};

extern Logger logger;

inline void Logger::begin() {
  _fsReady = LittleFS.begin();
  if (!_fsReady) {
    Serial.println(F("[LOG] LittleFS not available, memory-only mode"));
  } else {
    Serial.println(F("[LOG] Logger initialized with FS"));
  }
}

inline void Logger::log(LogLevel lvl, const String& tag, const String& msg) {
  LogEntry e;
  e.timestamp = millis() / 1000;
  e.level   = lvl;
  e.tag     = tag;
  e.message = msg;

  _buffer[_head % MAX_LOG_LINES] = e;
  _head++;
  if (_count < MAX_LOG_LINES) _count++;

  String line = "[" + String(e.timestamp) + "][" +
                _levelStr(lvl) + "][" + tag + "] " + msg;
  Serial.println(line);

  if (_fsReady) _writeFS(line);
}

inline String Logger::_levelStr(LogLevel l) {
  switch(l) {
    case LogLevel::DEBUG:  return "DBG";
    case LogLevel::INFO:   return "INF";
    case LogLevel::WARN:   return "WRN";
    case LogLevel::ERROR:  return "ERR";
    case LogLevel::ATTACK: return "ATK";
    default:               return "???";
  }
}

inline void Logger::_writeFS(const String& line) {
  File f = LittleFS.open(LOG_FILE, "a");
  if (f) { f.println(line); f.close(); }
}

inline String Logger::getRecentJSON(int limit) {
  String json = "[";
  int start = max(0, _count - limit);
  bool first = true;
  for (int i = start; i < _count; i++) {
    LogEntry& e = _buffer[i % MAX_LOG_LINES];
    if (!first) json += ",";
    first = false;
    json += "{\"t\":" + String(e.timestamp) +
            ",\"lvl\":\"" + _levelStr(e.level) + "\"" +
            ",\"tag\":\"" + e.tag + "\"" +
            ",\"msg\":\"" + e.message + "\"}";
  }
  json += "]";
  return json;
}

inline void Logger::clearLogs() {
  _head = 0; _count = 0;
  if (_fsReady) LittleFS.remove(LOG_FILE);
}

Logger logger;
