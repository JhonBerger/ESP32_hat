#pragma once

// Hardware and behaviour constants. Confirm LED_COUNT and LED_PIN with Bernd.
#define LED_COUNT 36
#define LED_PIN 1            // D0 / GPIO1 (not verified against the pinout)
#define LED_MAX_MA 900
#define LED_VOLTS 5
#define FRAME_MS 20
#define WIFI_SSID "ESP-NM"
#define WIFI_PASS "NiklasPhD2026"
#define MDNS_NAME "hat"
#define WATCHDOG_MS 2000
#define STATUS_MS 200
#define DRIVE_MAX_RAD_S 6.0f
#define TURBO_MS 3000        // turbo duration, restarted by every press
#define TURBO_FACTOR 2.0f    // turbo doubles the set speed, capped at DRIVE_MAX_RAD_S
