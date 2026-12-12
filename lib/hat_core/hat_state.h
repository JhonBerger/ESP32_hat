#pragma once
#include "config.h"
#include "hat_types.h"

struct LightState {
  LightMode mode;
  Rgb color;
  uint8_t bri;
  uint8_t speed;
  Rgb pixels[LED_COUNT];
};

struct DriveTarget {
  bool en;
  float speed;
};

struct HatState {
  LightState light;
  DriveTarget drive;
  uint32_t last_rx_ms;
  bool pixels_dirty;
};

void state_init(HatState& s);
// Every command (Ping included) refreshes the watchdog timestamp.
void state_apply(HatState& s, const Command& c, uint32_t now_ms);
// Returns true if it just disabled the drive.
bool state_watchdog(HatState& s, uint32_t now_ms);
