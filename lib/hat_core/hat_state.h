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
  float speed;
  uint8_t mode;  // DRIVE_MODE_SPEED or DRIVE_MODE_DUTY
  float duty;    // 0..1, used in duty mode
};

struct HatState {
  LightState light;
  DriveTarget drive;
  uint32_t last_rx_ms;
  bool pixels_dirty;
  uint32_t turbo_until_ms;  // 0 = off
  bool chase_rev;           // setting: chase against the drive direction (saved in NVS by main)
};

void state_init(HatState& s);
// Every command (Ping included) refreshes the watchdog timestamp.
void state_apply(HatState& s, const Command& c, uint32_t now_ms);
// Returns true if it just disabled the drive.
bool state_watchdog(HatState& s, uint32_t now_ms);
// True while turbo runs (wrap-safe).
bool state_turbo_active(const HatState& s, uint32_t now_ms);
// Chase follows the car: direction = sign of drive.speed times CHASE_DIR_SIGN,
// inverted when chase_rev is set,
// kept while the speed is 0. Call on every loop pass.
void state_follow_drive(HatState& s, uint32_t now_ms);
// Speed to command: drive.speed, times TURBO_FACTOR during turbo, clamped to +-DRIVE_MAX_RAD_S.
// 0 in duty mode.
float state_drive_target(const HatState& s, uint32_t now_ms);
// Duty to command (0..1): drive.duty in duty mode, else 0.
float state_drive_duty(const HatState& s);
