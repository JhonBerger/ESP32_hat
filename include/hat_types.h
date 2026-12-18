#pragma once
#include <stddef.h>
#include <stdint.h>

struct Rgb {
  uint8_t r, g, b;
};

enum class LightMode : uint8_t { Solid, Chase, Rainbow, Pulse, Custom, Off };
enum class CmdType : uint8_t { None, Light, Pixel, Drive, Stop, Ping, Turbo, Config };

struct DriveStatus {
  bool en;
  float set_pct;  // speed set, 0..100 %
  float act_pct;  // speed applied (= duty), 0..100 %
  float vbat;  // NAN if unknown
  bool link;   // drive reachable (ESP-LEDs: ESP-NOW frames from ESP-motor arrive)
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
  float drive_speed;  // percent, 0..100
  bool has_chase_rev;
  bool chase_rev;  // Config: chase runs against the drive direction
};
