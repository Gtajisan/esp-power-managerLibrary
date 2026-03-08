# ESP-PowerManager-Pro

[![Version](https://img.shields.io/badge/version-1.0.0-green?style=flat-square)](.)
[![Platform](https://img.shields.io/badge/platform-ESP32%20%2F%20ESP8266-cyan?style=flat-square)](.)
[![Python](https://img.shields.io/badge/python-3.10%2B-blue?style=flat-square)](.)
[![License](https://img.shields.io/badge/license-MIT-yellow?style=flat-square)](LICENSE)
[![Developer](https://img.shields.io/badge/dev-Farhan-orange?style=flat-square)](https://github.com/Gtajisan)

> **Advanced ESP32 Security & Power Management Toolkit**
> Combining the best of [espPowerManagement](https://github.com/anbuinfosec/espPowerManagement) and [FARHAN-Shot-v2](https://github.com/GazaOS/FARHAN-Shot-v2) — rebuilt from scratch with modern architecture.

---

## Overview

**ESP-PowerManager-Pro** is a professional-grade security research and power management toolkit for ESP32/ESP8266 devices. It provides a full-featured web dashboard, REST API, Python companion app, and real-time monitoring — all running directly on the ESP32.

```
┌─────────────────────────────────────────────────────────────┐
│                  ESP-PowerManager-Pro                        │
│                                                             │
│   ESP32/8266 Firmware          Python Companion             │
│   ──────────────────           ────────────────             │
│   • Web Dashboard              • Live Rich Terminal UI      │
│   • REST API (JSON)            • WiFi Scanner View          │
│   • Power Management           • Network Vulnerability      │
│   • WiFi Scanner               • Power Stats Monitor        │
│   • Packet Sniffer             • HTML Report Generator      │
│   • PenTest Tools              • Serial Bridge              │
│   • Logger (FS)                • Attack Console             │
└─────────────────────────────────────────────────────────────┘
```

---

## Features

### ESP32 Firmware
- **Power Management** — ECO / NORMAL / TURBO / MODEM_SLEEP / LIGHT_SLEEP / DEEP_SLEEP modes
- **Battery Monitoring** — voltage reading, percentage, low-battery auto-protection
- **CPU Control** — dynamic frequency scaling (80/160/240 MHz)
- **WiFi Scanner** — SSID, BSSID, RSSI, channel, encryption, WPS detection, vendor lookup
- **Packet Sniffer** — promiscuous mode capture with packet type breakdown
- **Deauth Tool** — send deauthentication frames (ESP8266, ethical use only)
- **Beacon Flood** — fake beacon frame testing (ESP8266)
- **Channel Hopping** — full-spectrum WiFi analysis
- **Web Dashboard** — dark hacker-theme single-page app at 192.168.4.1
- **REST API** — full JSON API for all features
- **Logger** — structured log system with LittleFS persistence
- **Serial Commands** — scan / info / power / sniff / stop / logs

### Python Companion App
- **Live Dashboard** — Rich multi-panel real-time display
- **WiFi Scanner** — colorized results table with risk assessment
- **Network Analyzer** — vulnerability fingerprinting and remediation
- **Power Stats** — battery history graph (plotext)
- **Attack Console** — guided ethical penetration testing
- **Report Generator** — HTML + JSON reports
- **Serial Bridge** — UART communication with ESP32

---

## Hardware Requirements

| Component           | Required | Notes                                |
|---------------------|----------|--------------------------------------|
| ESP32 or ESP8266    | ✓        | Any variant (DevKit, NodeMCU, etc.)  |
| USB Cable           | ✓        | For flashing and serial              |
| LiPo Battery        | Optional | For voltage/battery monitoring       |
| Voltage Divider     | Optional | 100kΩ + 100kΩ to ADC pin             |

### Battery Voltage Divider Wiring
```
Battery (+) ──── 100kΩ ──┬──── 100kΩ ──── GND
                          │
                         A0 (ESP32 GPIO34 recommended)
```

---

## Software Requirements

### Arduino IDE (Firmware)
- Arduino IDE 2.x or PlatformIO
- ESP32 board package by Espressif >= 2.0
- ESP8266 board package >= 3.0
- Libraries (install via Library Manager):
  - `ArduinoJson` by bblanchon >= 6.x
  - `LittleFS` (built-in with ESP32/8266 core)

### Python (Companion App)
- Python 3.10+
- Packages: `rich httpx pydantic plotext pyserial`

---

## Installation

### 1. Flash ESP32 Firmware

```bash
# Clone or download this project
git clone https://github.com/Gtajisan/esp-power-managerLibrary.git
cd esp-power-manager-pro/firmware
```

Open `ESP_PowerManager_Pro.ino` in Arduino IDE:

1. Select your board: **Tools > Board > ESP32 Dev Module** (or ESP8266 NodeMCU)
2. Set Upload Speed: **921600**
3. Set Flash Size: **4MB (FS: 1MB)**
4. Click **Upload**

### 2. Connect to ESP32

After flashing, connect to the ESP32's WiFi:
- **SSID:** `ESP-PwrMgr-Pro`
- **Password:** `esp32pro`
- **Dashboard:** Open browser → `http://192.168.4.1`

### 3. Install Python Companion

```bash
cd companion
pip install -r requirements.txt
python main.py
```

---

## Usage Guide

### Web Dashboard

Access at **http://192.168.4.1** after connecting to ESP32 WiFi.

| Tab          | Function                                              |
|--------------|-------------------------------------------------------|
| Dashboard    | Real-time overview of all stats                      |
| WiFi Scanner | Scan and analyze nearby networks                     |
| Power        | Switch power modes, view battery stats               |
| Packets      | Live packet sniffer with type breakdown              |
| PenTest      | Deauth and beacon flood tools (ethical use only)     |
| Logs         | Real-time log stream                                 |
| System       | Hardware info, developer credits                     |

### REST API Reference

| Method | Endpoint               | Description                        |
|--------|------------------------|------------------------------------|
| GET    | `/health`              | Status check                       |
| GET    | `/api/info`            | Full system information            |
| GET    | `/api/power`           | Power stats JSON                   |
| POST   | `/api/power/mode`      | Set power mode `{mode:"TURBO"}`    |
| GET    | `/api/wifi/scan`       | Trigger scan, return networks      |
| GET    | `/api/wifi/clients`    | List connected clients             |
| GET    | `/api/wifi/packets`    | Packet sniffer stats               |
| POST   | `/api/sniffer/start`   | Start packet sniffer               |
| POST   | `/api/sniffer/stop`    | Stop packet sniffer                |
| POST   | `/api/attack/deauth`   | Send deauth frames (auth required) |
| POST   | `/api/attack/beacon`   | Send beacon frames (auth required) |
| POST   | `/api/attack/stop`     | Stop all attacks                   |
| GET    | `/api/logs`            | Fetch recent logs                  |

**API Authentication** (for attack endpoints):
```
Header: X-Token: ESP32PRO-TOKEN-2024
```

### Serial Commands

Connect via Serial Monitor (115200 baud):
```
scan    → Trigger WiFi scan and print table
info    → Print hardware summary
power   → Show power stats JSON
turbo   → Set TURBO mode (240MHz)
eco     → Set ECO mode (80MHz)
normal  → Set NORMAL mode (160MHz)
sniff   → Start packet sniffer on ch1
stop    → Stop sniffer / attack
logs    → Print recent logs JSON
help    → Show command list
```

---

## Project Structure

```
esp-power-manager-pro/
├── firmware/
│   ├── ESP_PowerManager_Pro.ino     ← Main entry point
│   ├── config.h                     ← All settings & constants
│   ├── core/
│   │   ├── power_manager.h/.cpp     ← Power management engine
│   │   └── hardware_info.h          ← Hardware diagnostics
│   ├── wifi_tools/
│   │   ├── wifi_scanner.h           ← Network scanner
│   │   └── packet_tools.h           ← Sniffer & attack tools
│   ├── web/
│   │   ├── dashboard_ui.h           ← Embedded HTML dashboard
│   │   └── api_routes.h             ← REST API handlers
│   └── utils/
│       └── logger.h                 ← Logging system
├── companion/
│   ├── main.py                      ← CLI entry point
│   ├── dashboard.py                 ← Rich live dashboard
│   ├── modules/
│   │   ├── scanner.py               ← WiFi scan viewer
│   │   ├── network_analyzer.py      ← Vulnerability engine
│   │   ├── power_stats.py           ← Power monitor
│   │   ├── reporter.py              ← HTML/JSON reports
│   │   └── serial_bridge.py         ← UART bridge
│   ├── logs/                        ← Auto-saved scan logs
│   ├── reports/                     ← Generated reports
│   └── requirements.txt
├── docs/
│   ├── API.md
│   └── ETHICS.md
└── README.md
```

---

## Ethical Use Disclaimer

> ⚠️ **THIS TOOL IS FOR EDUCATIONAL AND AUTHORIZED SECURITY TESTING ONLY.**
>
> - Only use on networks and devices you **own** or have **explicit written permission** to test.
> - Unauthorized network scanning, packet injection, or deauthentication attacks are **illegal** in most countries.
> - The developer (Farhan) is not responsible for any misuse of this tool.
> - By using this software you agree to comply with all applicable laws and regulations.

---

## Credits

Inspired by and built upon concepts from:
- [anbuinfosec/espPowerManagement](https://github.com/anbuinfosec/espPowerManagement)
- [GazaOS/FARHAN-Shot-v2](https://github.com/GazaOS/FARHAN-Shot-v2)

**Developer:** Farhan
**GitHub:** [github.com/Gtajisan](https://github.com/Gtajisan)
**Email:** [ffjisan804@gmail.com](mailto:ffjisan804@gmail.com)

---

## License

MIT License — see [LICENSE](LICENSE) for details.
