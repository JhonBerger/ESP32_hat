#include "hat_state.h"

void state_init(HatState& s) {
  s.light.mode = LightMode::Rainbow;
  s.light.color = {255, 140, 0};
  s.light.bri = 80;
  s.light.speed = 5;
  for (int i = 0; i < LED_COUNT; i++) s.light.pixels[i] = {0, 0, 0};
  s.drive = {false, 0.0f};
  s.last_rx_ms = 0;
  s.pixels_dirty = false;
}

void state_apply(HatState& s, const Command& c, uint32_t now_ms) {
  s.last_rx_ms = now_ms;
  switch (c.type) {
    case CmdType::Light:
      if (c.has_mode) s.light.mode = c.mode;
      if (c.has_color) s.light.color = c.color;
      if (c.has_bri) s.light.bri = c.bri;
      if (c.has_speed) s.light.speed = c.speed;
      break;
    case CmdType::Pixel:
      if (c.pixel < LED_COUNT) {
        s.light.pixels[c.pixel] = c.color;
        s.light.mode = LightMode::Custom;
        s.pixels_dirty = true;
      }
      break;
    case CmdType::Drive:
      s.drive.en = c.drive_en;
      s.drive.speed = c.drive_speed;
      break;
    case CmdType::Stop:
      s.drive = {false, 0.0f};
      break;
    default:
      break;
  }
}

bool state_watchdog(HatState& s, uint32_t now_ms) {
  if (!s.drive.en) return false;
  if (uint32_t(now_ms - s.last_rx_ms) <= WATCHDOG_MS) return false;
  s.drive = {false, 0.0f};
  return true;
}
