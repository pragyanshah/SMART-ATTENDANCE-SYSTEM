# SMART-ATTENDANCE-SYSTEM

![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=flat-square)
![Sensor](https://img.shields.io/badge/Sensor-R307S%20Optical%20Fingerprint-0ea5e9?style=flat-square)
![Storage](https://img.shields.io/badge/Storage-LittleFS%20%2B%20Google%20Sheets-10b981?style=flat-square)
![License](https://img.shields.io/badge/License-MIT-slate?style=flat-square)

An **ESP32 + R307S Biometric Student Attendance System** with a built-in real-time Wi-Fi web dashboard, persistent flash storage (`LittleFS`), CSV export, and optional **Google Sheets live sync** — built without Arduino IoT Cloud.

Students enroll their Name, Roll Number, Department, and Fingerprint directly from the web dashboard, and touching the R307S sensor immediately marks them **Present** with live status updates and timestamps.

---

## Features

- **ESP32-Hosted Web Dashboard (No Cloud Lock-in):** Served straight from the ESP32 over local Wi-Fi (`WebServer` + `PROGMEM`), with automatic **SoftAP Hotspot fallback** (`ESP32-Attendance`) when no router is available.
- **Live 4-Step Dashboard Enrollment:** Register student details from the browser and follow real-time R307S scan prompts (`Place Finger` → `Lift Finger` → `Place Again` → `Saved`).
- **Instant Touch-to-Present:** Validating a finger via `fingerSearch(1)` updates the live scan banner, activity log, and student attendance table within a second.
- **Attendance Analytics & Controls:**
  - Live summary cards (**Registered**, **Present**, **Absent**, **Attendance %**)
  - Search by Name, Roll No, Department, or Finger ID
  - Filter by Date and Status (`All` / `Present` / `Absent`)
  - Manual **Mark Present / Unmark** override & full student/template deletion (`deleteModel`)
  - One-click **Export CSV** (`attendance_YYYY-MM-DD.csv`)
- **Optional Google Sheets Live Sync:** Deploy [`google_sheets/Code.gs`](google_sheets/Code.gs) as a Google Apps Script Web App and paste its URL into `config.h` to append every check-in directly to Google Sheets over HTTPS.

---

## System Architecture

```mermaid
flowchart LR
    R307S["R307S Fingerprint Sensor"] <-->|"UART2 (57600 baud, GPIO16/17)"| ESP32["ESP32 Microcontroller"]
    ESP32 <-->|"Students & CSV Logs"| LFS["LittleFS Flash Storage"]
    ESP32 -->|"HTTP UI & REST API"| WIFI["Local Wi-Fi / SoftAP"]
    WIFI <-->|"Browser (Laptop / Mobile)"| UI["Attendance Web Dashboard"]
    ESP32 -.->|"Optional HTTPS POST (when online)"| GAS["Google Apps Script (Code.gs)"]
    GAS -.-> GS["Google Sheets"]
```

---

## Hardware Wiring (ESP32 ↔ R307S)

| R307S Pin | ESP32 Pin | Notes |
|---|---|---|
| `VCC` | `5V` or `VIN` | Power supply (check module rating) |
| `GND` | `GND` | Common ground |
| `TX` | `GPIO16` (`RX2`) | Verify module UART TX logic is `3.3V` |
| `RX` | `GPIO17` (`TX2`) | Configured in `config.h` |
| `TOUCH` / `NC` | Not connected | Unused |

> **Important Hardware Checks:**
> - **ESP32-WROVER (PSRAM) boards:** `GPIO16` and `GPIO17` are reserved for PSRAM—update `SENSOR_RX_PIN` and `SENSOR_TX_PIN` in [`config.h`](firmware/smart_attendance_esp32/config.h) (e.g. `GPIO26` and `GPIO27`).
> - **3.3V Logic Safety:** ESP32 GPIO pins are `3.3V`-only. Confirm your R307S module outputs `3.3V` TTL on `TX` when powered from `5V`/`VIN` (use a resistor divider if your variant outputs `5V` UART).

---

## Repository Structure

```text
SMART-ATTENDANCE-SYSTEM/
├── dashboard/
│   └── index.html                       # Standalone dashboard HTML (connects via ESP32 IP)
├── firmware/
│   └── smart_attendance_esp32/
│       ├── smart_attendance_esp32.ino   # Main ESP32 firmware & non-blocking R307S state machine
│       ├── config.h                     # Wi-Fi, pins, security level & Google Script URL
│       ├── types.h                      # Shared Student, AttendanceMark & state enums
│       └── web_ui.h                     # Embedded PROGMEM HTML served by ESP32
├── google_sheets/
│   └── Code.gs                          # Google Apps Script webhook for live Google Sheets sync
├── .gitignore
├── LICENSE
└── README.md
```

---

## Setup & Installation

### 1. Arduino IDE Prerequisites
1. Install the **ESP32 Board Package** (*Espressif Systems*) in Arduino IDE Boards Manager.
2. Install **Adafruit Fingerprint Sensor Library** (`Adafruit_Fingerprint.h`) from Library Manager.

### 2. Configure Wi-Fi & Pins
Open [`firmware/smart_attendance_esp32/config.h`](firmware/smart_attendance_esp32/config.h):
```cpp
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"
```
- If you leave these as defaults or Wi-Fi is out of range, the ESP32 automatically starts a local Wi-Fi hotspot named **`ESP32-Attendance`** (password: `12345678`) at **`http://192.168.4.1`**.
- Adjust `GMT_OFFSET_SEC` if needed (default `19800` for IST UTC+5:30). Even without internet, opening the dashboard automatically syncs the ESP32 clock from your browser.

### 3. Flash the ESP32
1. Open `firmware/smart_attendance_esp32/smart_attendance_esp32.ino` in Arduino IDE.
2. Select your ESP32 board (e.g. *ESP32 Dev Module*) and COM port, then click **Upload**.
3. Open **Serial Monitor** at **`115200` baud** to view the sensor initialization status and dashboard URL (`http://<ESP32-IP>`).

### 4. *(Optional)* Enable Live Google Sheets Sync
1. Open your Google Sheet → **Extensions → Apps Script**.
2. Paste the contents of [`google_sheets/Code.gs`](google_sheets/Code.gs) and save.
3. Click **Deploy → New deployment → Web app**:
   - **Execute as:** `Me`
   - **Who has access:** `Anyone`
4. Copy the `https://script.google.com/macros/s/.../exec` URL into `GOOGLE_SCRIPT_URL` in [`config.h`](firmware/smart_attendance_esp32/config.h) and re-upload the sketch.

---

## REST API Reference

| Method | Endpoint | Purpose |
|---|---|---|
| `GET` | `/` | Serves the embedded HTML attendance dashboard |
| `GET` | `/api/state?date=YYYY-MM-DD` | Returns sensor status, last scan event, enrollment step & roster |
| `POST` | `/api/time` | Syncs ESP32 clock (`date`, `time`) from browser |
| `POST` | `/api/enroll/start` | Starts live R307S enrollment (`name`, `rollNo`, `department`, `fingerId`) |
| `POST` | `/api/enroll/cancel` | Cancels active enrollment and returns to attendance mode |
| `POST` | `/api/attendance/mark` | Manual override (`fingerId`, `date`, `status=Present\|Absent`) |
| `POST` | `/api/students/delete` | Removes student from LittleFS and deletes template from R307S |
| `POST` | `/api/database/reset` | Clears a date (`scope=date`) or resets all stored records (`scope=all`) |

---

## Troubleshooting

- **R307S sensor not detected:** Verify `TX ↔ GPIO16` and `RX ↔ GPIO17` (crossed TX/RX), check `57600` baud, and ensure solid `5V`/`GND` power.
- **Finger scans don't match:** Keep `FINGER_SECURITY_LEVEL` at `1` during initial testing, clean the optical prism, and keep the finger flat during both enrollment scans. This firmware uses `fingerSearch(1)` instead of `fingerFastSearch()` for wider R307S compatibility.
- **Cannot reach `192.168.1.x`:** Connect directly to the fallback hotspot **`ESP32-Attendance`** (`12345678`) and open `http://192.168.4.1`.

---

## License

Released under the [MIT License](LICENSE).
