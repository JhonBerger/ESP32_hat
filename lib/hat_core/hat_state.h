#pragma once
#include "config.h"
#include "hat_types.h"

struct LightState {
  LightMode mode;
  Rgb color;
  uint8_t bri;
  uint8_t speed;
  Rgb pixels[LED_COUNT];
  // Chase position, re-anchored when the direction or the speed changes so the
  // light turns around where it is: pos = p0 + dir * (now - t0) * speed, in 1/100 LED.
  int8_t chase_dir;   // -1 = reverse, anything else = forward
  uint32_t chase_t0;
  int32_t chase_p0;
};

struct DriveTarget {
  bool en;
  float speed;  // percent, 0..100
};

struct HatState {
  LightState light;
  DriveTarget drive;
  uint32_t last_rx_ms;
  bool pixels_dirty;
  uint32_t turbo_until_ms;  // 0 = off
  uint8_t motor;            // MOTOR_DC or MOTOR_BLDC, default DC, not saved
  bool chase_rev;           // setting: chase against the drive direction (saved in NVS by main)
};

void state_init(HatState& s);
// Every command (Ping included) refreshes the watchdog timestamp.
void state_apply(HatState& s, const Command& c, uint32_t now_ms);
// Returns true if it just disabled the drive.
bool state_watchdog(HatState& s, uint32_t now_ms);
// True while turbo runs (wrap-safe).
bool state_turbo_active(const HatState& s, uint32_t now_ms);
// Chase follows the car: the speed is never negative, so the direction is CHASE_DIR_SIGN,
// inverted when chase_rev is set; kept while the speed is 0. Call on every loop pass.
void state_follow_drive(HatState& s, uint32_t now_ms);
// Speed to command in percent: drive.speed, times TURBO_FACTOR during turbo, clamped to 0..DRIVE_MAX_PCT.
float state_drive_target(const HatState& s, uint32_t now_ms);
