#pragma once

// Hardware and behaviour constants, shared by ESP-LEDs and ESP-motor.

// ESP-LEDs (Bernd's control box): 38 WS2812B, data on D1 / GPIO2 through two
// inverters of a SN74HCT14N (non-inverting overall), 330 Ohm to DIN.
#define LED_COUNT 38
#define LED_PIN 2            // D1 / GPIO2 (Berndole-LED README, 2026-12-17)
#define LED_MAX_MA 900
#define LED_VOLTS 5
#define FRAME_MS 20
#define CHASE_DIR_SIGN 1     // chase runs with the car; set -1 if it runs against it on the assembled hat

// Phone side (ESP-LEDs only)
#define WIFI_SSID "ESP-NM"
#define WIFI_PASS "NiklasPhD2026"
#define MDNS_NAME "hat"
#define WATCHDOG_MS 2000     // phone silent this long -> drive off
#define STATUS_MS 200

// Radio link ESP-LEDs <-> ESP-motor (ESP-NOW, lib/link/link_msg.h)
#define LINK_CHANNEL 1       // WiFi channel of the AP and of the ESP-NOW link
#define LINK_PERIOD_MS 100   // ESP-LEDs repeats the drive command this often
#define LINK_MIN_GAP_MS 20   // a changed command is sent at most this often
#define LINK_TIMEOUT_MS 500  // no frame this long -> ESP-motor stops, ESP-LEDs shows "no link"

// Drive (ESP-motor)
#define DRIVE_MAX_RAD_S 6.0f
#define TURBO_MS 3000        // turbo duration, restarted by every press
#define TURBO_FACTOR 2.0f    // turbo doubles the set speed, capped at DRIVE_MAX_RAD_S
// DC test drive (env motor_dc): one low-side switch on D0 / GPIO1, free in the FOC pin plan
#define DC_PWM_PIN 1         // D0 / GPIO1
#define DC_PWM_HZ 20000      // above hearing for the motor; an LED does not care
#define DC_PWM_BITS 10
#define DUTY_SLEW_PER_S 2.0f // open-loop duty test: 0 to 100 % in 0.5 s
