#include "hat_state.h"

#include "effects.h"

static void chase_anchor(LightState& l, uint32_t now_ms) {
  l.chase_p0 = effects_chase_pos(l, now_ms, LED_COUNT);
  l.chase_t0 = now_ms;
}

void state_init(HatState& s) {
  s.light.mode = LightMode::Rainbow;
  s.light.color = {255, 140, 0};
  s.light.bri = 80;
  s.light.speed = 5;
  s.light.chase_dir = 1;
  s.light.chase_t0 = 0;
  s.light.chase_p0 = 0;
  for (int i = 0; i < LED_COUNT; i++) s.light.pixels[i] = {0, 0, 0};
  s.drive = {false, 0.0f, DRIVE_MODE_SPEED, 0.0f};
  s.last_rx_ms = 0;
  s.pixels_dirty = false;
  s.turbo_until_ms = 0;
  s.chase_rev = false;
}

void state_apply(HatState& s, const Command& c, uint32_t now_ms) {
  s.last_rx_ms = now_ms;
  switch (c.type) {
    case CmdType::Light:
      if (c.has_mode) s.light.mode = c.mode;
      if (c.has_color) s.light.color = c.color;
      if (c.has_bri) s.light.bri = c.bri;
      if (c.has_speed && c.speed != s.light.speed) {
        chase_anchor(s.light, now_ms);
        s.light.speed = c.speed;
      }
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
      s.drive.mode = DRIVE_MODE_SPEED;
      s.drive.duty = 0.0f;
      if (!c.drive_en) s.turbo_until_ms = 0;
      break;
    case CmdType::Duty:
      s.drive.en = c.drive_en;
      s.drive.mode = DRIVE_MODE_DUTY;
      s.drive.duty = c.drive_duty;
      s.drive.speed = 0.0f;
      s.turbo_until_ms = 0;
      break;
    case CmdType::Stop:
      s.drive = {false, 0.0f, DRIVE_MODE_SPEED, 0.0f};
      s.turbo_until_ms = 0;
      break;
    case CmdType::Config:
      if (c.has_chase_rev && c.chase_rev != s.chase_rev) {
        s.chase_rev = c.chase_rev;
        chase_anchor(s.light, now_ms);  // turn the light around at once, where it is
        s.light.chase_dir = s.light.chase_dir < 0 ? 1 : -1;
      }
      break;
    case CmdType::Turbo:
      if (s.drive.en && s.drive.mode == DRIVE_MODE_SPEED) s.turbo_until_ms = now_ms + TURBO_MS;
      break;
    default:
      break;
  }
}

void state_follow_drive(HatState& s, uint32_t now_ms) {
  float v = s.drive.mode == DRIVE_MODE_DUTY ? 0.0f : s.drive.speed;
  v = v * CHASE_DIR_SIGN * (s.chase_rev ? -1 : 1);
  if (v == 0.0f) return;
  int8_t want = v < 0 ? -1 : 1;
  int8_t have = s.light.chase_dir < 0 ? -1 : 1;
  if (want == have) return;
  chase_anchor(s.light, now_ms);
  s.light.chase_dir = want;
}

bool state_watchdog(HatState& s, uint32_t now_ms) {
  if (!s.drive.en) return false;
  if (uint32_t(now_ms - s.last_rx_ms) <= WATCHDOG_MS) return false;
  s.drive = {false, 0.0f, DRIVE_MODE_SPEED, 0.0f};
  s.turbo_until_ms = 0;
  return true;
}

bool state_turbo_active(const HatState& s, uint32_t now_ms) {
  if (s.turbo_until_ms == 0) return false;
  return int32_t(s.turbo_until_ms - now_ms) > 0;
}

float state_drive_target(const HatState& s, uint32_t now_ms) {
  if (s.drive.mode == DRIVE_MODE_DUTY) return 0.0f;
  float v = s.drive.speed;
  if (state_turbo_active(s, now_ms)) v *= TURBO_FACTOR;
  if (v > DRIVE_MAX_RAD_S) v = DRIVE_MAX_RAD_S;
  if (v < -DRIVE_MAX_RAD_S) v = -DRIVE_MAX_RAD_S;
  return v;
}

float state_drive_duty(const HatState& s) {
  return s.drive.mode == DRIVE_MODE_DUTY && s.drive.en ? s.drive.duty : 0.0f;
}
