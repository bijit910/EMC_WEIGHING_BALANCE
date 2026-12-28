<div align="center">

<img src="assets/logo.png" alt="EMC logo" width="140">

# EMC SmartScale

**A Wi-Fi weighing balance with a live dashboard on your phone. No internet, no app.**

![ESP8266](https://img.shields.io/badge/ESP8266-NodeMCU-1f6feb)
![ESP32](https://img.shields.io/badge/ESP32-Dev_Module-e7352c)
![Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-00979d)
![ADC](https://img.shields.io/badge/ADC-NAU7802_24--bit-7c3aed)

<img src="assets/dashboard.png" alt="EMC SmartScale dashboard" width="340">

<sub>Dashboard preview with sample data</sub>

</div>

## ✨ Features

- 📱 **Live dashboard**: animated gauge, history chart, peak and capacity used
- ⚖️ **Units**: grams, kilograms or pounds
- 🎯 **Guided calibration**: two steps, saved to flash
- 🔄 **Auto tare** at power-up
- 🧹 **Steady readings**: median filter, adaptive smoothing and a stability indicator
- 📟 **16x2 LCD** that works without a phone
- 🔌 **Self-recovering**: reports a lost sensor and keeps retrying

## 🧩 Variants

| | ESP8266 | ESP32 |
|---|---|---|
| Sketch folder | [`SmartScale/`](SmartScale) | [`withESP32/SmartScaleESP32/`](withESP32/SmartScaleESP32) |
| Board | NodeMCU 1.0 (ESP-12E) | ESP32 Dev Module |
| Load cell | 20 kg | 6 kg |
| SDA / SCL | D2 / D1 | GPIO 21 / 22 |

## 🔧 Hardware

- One of the boards above
- NAU7802 24-bit load cell amplifier
- Load cell (20 kg or 6 kg)
- 16x2 LCD with I2C backpack

### Wiring

```mermaid
flowchart LR
    LC[Load cell] -- "E+ E- A+ A-" --> ADC[NAU7802]
    ADC -- I2C --- MCU[ESP8266 / ESP32]
    MCU -- I2C --- LCD[16x2 LCD]
    MCU -. Wi-Fi hotspot .- PHONE[Phone browser]
```

The NAU7802 and the LCD share the same SDA and SCL lines. Power the NAU7802 from 3.3 V, and check the supply voltage your LCD module needs.

## 🚀 Getting started

### 1. Install the libraries

From the Arduino Library Manager:

- **SparkFun Qwiic Scale NAU7802 Arduino Library** (tested with 1.0.6)
- **LiquidCrystal I2C** by Frank de Brabander (tested with 2.0.0)

Board packages: `esp8266` 3.1.2 or `esp32` 4.0.0.

### 2. Upload

Open the sketch for your board in the Arduino IDE and upload it. Keep `web_page.h` and `src/` next to the `.ino` file.

With `arduino-cli`, replace the port with yours:

```bash
# ESP8266
arduino-cli compile --upload -b esp8266:esp8266:nodemcuv2 -p /dev/ttyUSB0 SmartScale

# ESP32
arduino-cli compile --upload -b esp32:esp32:esp32 -p /dev/ttyUSB0 withESP32/SmartScaleESP32
```

### 3. Connect

1. Join the Wi-Fi network **`SmartScale`** (password `scale1234`)
2. Open **http://192.168.4.1**

## 🎯 Calibration

1. Tap **Calibrate**
2. Empty the platform and tap **Next**
3. Place a known weight in the centre, enter its value in grams and tap **Save**

Use as heavy a known weight as you can (50 g is the minimum) for better accuracy.

## 🌐 HTTP API

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/api/data` | Weight and status as JSON |
| `POST` | `/api/tare` | Set zero |
| `POST` | `/api/calibrate?weight=500` | Calibrate with a known weight in grams |
| `POST` | `/api/reset` | Erase the saved calibration |

## 📁 Project layout

```
├── SmartScale/               # ESP8266 firmware
│   ├── SmartScale.ino
│   ├── web_page.h            # dashboard (HTML, CSS, JS)
│   └── src/assets/logo.h     # logo served by the board
├── withESP32/
│   └── SmartScaleESP32/      # ESP32 firmware, same structure
└── assets/                   # logo and screenshot
```

If you change `assets/logo.svg`, copy its contents into both `logo.h` files and upload again.

## ⚠️ Security

The hotspot password is public in this repository, and anyone connected can tare or erase the calibration. Change `AP_PASS` in the sketch before real use.
