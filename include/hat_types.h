#pragma once
#include <stddef.h>
#include <stdint.h>

struct Rgb {
  uint8_t r, g, b;
};

enum class LightMode : uint8_t { Solid, Chase, Rainbow, Pulse, Custom, Off };
enum class CmdType : uint8_t { None, Light, Pixel, Drive, Stop, Ping, Turbo, Config, Duty };

// Drive mode: closed speed reference, or open-loop duty cycle (test mode).
#define DRIVE_MODE_SPEED 0
#define DRIVE_MODE_DUTY 1

struct DriveStatus {
  bool en;
  float set_rad_s;
  float act_rad_s;
  float vbat;  // NAN if unknown
  bool link;   // drive reachable (ESP-LEDs: ESP-NOW frames from ESP-motor arrive)
  uint8_t mode;  // DRIVE_MODE_SPEED or DRIVE_MODE_DUTY
  float duty;    // duty actually applied, 0..1
};

struct Command {
  CmdType type;
  bool has_mode, has_color, has_bri, has_speed;
  LightMode mode;
  Rgb color;
  uint8_t bri;
  uint8_t speed;
  uint16_t pixel;
  bool drive_en;
  float drive_speed;
  float drive_duty;  // Duty: 0..1
  bool has_chase_rev;
  bool chase_rev;  // Config: chase runs against the drive direction
};
