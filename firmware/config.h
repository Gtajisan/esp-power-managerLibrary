/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║              ESP-PowerManager-Pro  v1.0.0                    ║
 * ║                    config.h                                  ║
 * ╠══════════════════════════════════════════════════════════════╣
 * ║  Developer : Farhan                                          ║
 * ║  GitHub    : https://github.com/Gtajisan                     ║
 * ║  Email     : ffjisan804@gmail.com                            ║
 * ╚══════════════════════════════════════════════════════════════╝
 */

#pragma once

// ── Firmware Identity ──────────────────────────────────────────
#define FIRMWARE_VERSION    "1.0.0"
#define PROJECT_NAME        "ESP-PowerManager-Pro"
#define DEV_NAME            "Farhan"
#define DEV_GITHUB          "https://github.com/Gtajisan"
#define DEV_EMAIL           "ffjisan804@gmail.com"

// ── Access Point Config ────────────────────────────────────────
#define AP_SSID             "ESP-PwrMgr-Pro"
#define AP_PASSWORD         "esp32pro"
#define AP_IP_ADDR          "192.168.4.1"
#define AP_CHANNEL          6
#define AP_MAX_CONN         8

// ── Web Server ─────────────────────────────────────────────────
#define WEB_PORT            80
#define WS_PORT             81
#define DASHBOARD_USER      "admin"
#define DASHBOARD_PASS      "esp32pro"
#define API_TOKEN           "ESP32PRO-TOKEN-2024"

// ── Power Management ───────────────────────────────────────────
#define BATTERY_PIN         A0
#define BATTERY_MAX_V       4.2f
#define BATTERY_MIN_V       3.3f
#define BATTERY_DIVIDER     2.0f
#define LOW_BATTERY_THRESH  15
#define CPU_FREQ_ECO        80
#define CPU_FREQ_NORMAL     160
#define CPU_FREQ_TURBO      240
#define DEEP_SLEEP_SECS     30
#define LIGHT_SLEEP_US      10000000ULL

// ── WiFi Scanner ───────────────────────────────────────────────
#define MAX_NETWORKS        40
#define MAX_CLIENTS         20
#define SCAN_INTERVAL_MS    8000
#define CHANNEL_HOP_DELAY   150
#define MAX_CHANNELS        13
#define PACKET_BUFFER_SIZE  256

// ── Storage ────────────────────────────────────────────────────
#define EEPROM_SIZE         512
#define CONFIG_MAGIC        0xAB
#define LOG_FILE            "/logs.txt"
#define SCAN_FILE           "/scan.json"
#define MAX_LOG_LINES       200

// ── Hardware Pins (ESP32) ──────────────────────────────────────
#define LED_PIN             2
#define BUTTON_PIN          0
#define INA219_SDA          21
#define INA219_SCL          22

// ── Timing ─────────────────────────────────────────────────────
#define STATS_INTERVAL_MS   2000
#define CLIENT_UPDATE_MS    3000
#define LOG_FLUSH_MS        10000

// ── Encryption Types (string) ──────────────────────────────────
#define ENC_OPEN    "OPEN"
#define ENC_WEP     "WEP"
#define ENC_WPA     "WPA"
#define ENC_WPA2    "WPA2"
#define ENC_WPA3    "WPA3"
#define ENC_AUTO    "AUTO"
#define ENC_UNK     "UNKNOWN"

// ── Risk Levels ────────────────────────────────────────────────
#define RISK_CRITICAL "CRITICAL"
#define RISK_HIGH     "HIGH"
#define RISK_MEDIUM   "MEDIUM"
#define RISK_LOW      "LOW"
#define RISK_SAFE     "SAFE"
