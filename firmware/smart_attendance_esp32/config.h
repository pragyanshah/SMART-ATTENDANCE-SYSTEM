#pragma once

// =============================================================================
// Wi-Fi Configuration
// =============================================================================
// Enter your Wi-Fi router or phone hotspot credentials.
// If connection fails or credentials are left as default, ESP32 automatically
// launches an offline hotspot (SoftAP) so the dashboard always works.
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"
#define WIFI_CONNECT_TIMEOUT_MS 12000

// Fallback Offline Hotspot Credentials
#define AP_SSID "ESP32-Attendance"
#define AP_PASS "12345678"

// =============================================================================
// Optional Google Sheets Live Sync (via Google Apps Script Web App)
// =============================================================================
// Leave "" for local-only mode.
// To enable live Google Sheets logging, deploy google_sheets/Code.gs as a
// Web App and paste the "https://script.google.com/macros/s/.../exec" URL below.
#define GOOGLE_SCRIPT_URL ""

// =============================================================================
// Hardware Pinout & Serial Settings (ESP32 <-> R307S)
// =============================================================================
// R307S VCC -> ESP32 5V / VIN (verify R307S UART TX logic is 3.3V!)
// R307S GND -> ESP32 GND
// R307S TX  -> ESP32 GPIO16 (RX2)
// R307S RX  -> ESP32 GPIO17 (TX2)
#define SENSOR_RX_PIN 16
#define SENSOR_TX_PIN 17
#define SENSOR_BAUD 57600
#define MONITOR_BAUD 115200

// =============================================================================
// R307S Fingerprint Behavior
// =============================================================================
// Security level 1..5 (1 = tolerant for reliable matching, 3 = balanced default)
#define FINGER_SECURITY_LEVEL 1
#define MAX_TEMPLATE_ID 200
#define ENROLL_STEP_TIMEOUT_MS 30000
#define FINGER_POLL_INTERVAL_MS 150

// =============================================================================
// Timezone Offset (for NTP sync when internet is available)
// =============================================================================
// Default: UTC+5:30 (IST = 19800 seconds).
// Note: Even offline, opening the web dashboard syncs ESP32 time automatically.
#define GMT_OFFSET_SEC 19800
#define DAYLIGHT_OFFSET_SEC 0
