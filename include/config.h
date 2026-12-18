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
// Speed is a percentage, open loop and unidirectional: 100 % speed = 100 % duty.
#define DRIVE_MAX_PCT 100.0f
#define DRIVE_RAMP_PCT_PER_S 100.0f  // actual speed follows the set speed: 0 to 100 % in 1 s
#define TURBO_MS 3000        // turbo duration, restarted by every press
#define TURBO_FACTOR 2.0f    // turbo doubles the set speed, capped at DRIVE_MAX_PCT
// DC drive (env motor): one low-side switch on D0 / GPIO1, free in the FOC pin plan
#define DC_PWM_PIN 1         // D0 / GPIO1
#define DC_PWM_HZ 20000      // above hearing for the motor; an LED does not care
#define DC_PWM_BITS 10

// Motor selection (sent by the phone, carried in the ESP-NOW frames)
#define MOTOR_DC 0           // brushed DC motor on D0
#define MOTOR_BLDC 1         // brushless gimbal motor on the SimpleFOC Mini

// BLDC drive (env motor): DYS BGM2208-70 on a SimpleFOC Mini v2.3 (DRV8316), open-loop velocity, no encoder.
// Speed on the page stays 0..100 %; for the BLDC 100 % = BLDC_MAX_RAD_S.
#define BLDC_IN1_PIN 44      // D7 / GPIO44 (UART0 RX, free: log runs over USB) -> Mini IN1 (phase A)
#define BLDC_IN2_PIN 7       // D8 / GPIO7 -> Mini IN2 (phase B)
#define BLDC_IN3_PIN 8       // D9 / GPIO8 -> Mini IN3 (phase C)
#define BLDC_EN_PIN 9        // D10 / GPIO9 -> Mini EN (low = outputs off), 10 kOhm to GND
#define BLDC_CS1_PIN 5       // D4 / GPIO5 -> Mini current sense 1 (planned: hole not wired yet, not used in code)
#define BLDC_CS2_PIN 6       // D5 / GPIO6 -> Mini current sense 2 (planned: hole not wired yet, not used in code)
#define VSENSE_PIN 2         // D1 / GPIO2 (ADC1) <- Mini VCC / 11 (battery voltage)
#define VSENSE_FACTOR 11.0f
#define BLDC_POLE_PAIRS 7
#define BLDC_SUPPLY_V 7.4f   // 2S LiPo nominal (V); replaced by the measured VCC/11 voltage once the Mini is powered
#define BLDC_VOLTAGE_LIMIT 3.0f  // V; 2 V was too weak for 30 rad/s (estimate 0.45 A, about 2 W in the motor: watch the temperature)
#define BLDC_MAX_RAD_S 80.0f  // mechanical rad/s at 100 % (about 760 rpm): reached without load and without losing step on 2026-12-18 at 3 V, battery 7.4 V; with the arm and car it may slip earlier
#define BLDC_PWM_HZ 20000
#define BLDC_DIR_SIGN 1      // set -1 to turn the other way
// Battery protection on ESP-motor (needs Mini VCC/11 on D1; no cutoff while the reading is missing)
#define VBAT_CUTOFF_V 6.4f    // 2S LiPo: 3.2 V per cell; below this for VBAT_CUTOFF_MS both motors stop
#define VBAT_RESUME_V 6.8f    // motors allowed again above this (charged or swapped battery)
#define VBAT_CUTOFF_MS 2000
