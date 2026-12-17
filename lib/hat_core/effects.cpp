#include "effects.h"

static Rgb scale(Rgb c, uint32_t num, uint32_t den) {
  return {uint8_t(c.r * num / den), uint8_t(c.g * num / den), uint8_t(c.b * num / den)};
}

static Rgb hsv_to_rgb(uint8_t h) {
  // Full saturation and value; h in 0..255 maps to 0..360 degrees.
  uint8_t region = h / 43;
  uint8_t rem = uint8_t((h - region * 43) * 6);  // 0..252
  uint8_t q = uint8_t(255 - rem);
  switch (region) {
    case 0: return {255, rem, 0};
    case 1: return {q, 255, 0};
    case 2: return {0, 255, rem};
    case 3: return {0, q, 255};
    case 4: return {rem, 0, 255};
    default: return {255, 0, q};
  }
}

int32_t effects_chase_pos(const LightState& l, uint32_t now_ms, uint16_t n) {
  if (n == 0) return 0;
  int64_t span = int64_t(n) * 100;
  int64_t speed = l.speed < 1 ? 1 : l.speed;
  int64_t d = int64_t(uint32_t(now_ms - l.chase_t0)) * speed;
  int64_t p = (int64_t(l.chase_p0) + (l.chase_dir < 0 ? -d : d)) % span;
  if (p < 0) p += span;
  return int32_t(p);
}

void effects_render(const LightState& l, uint32_t now_ms, Rgb* out, uint16_t n) {
  if (n == 0) return;
  uint32_t speed = l.speed < 1 ? 1 : l.speed;
  switch (l.mode) {
    case LightMode::Solid:
      for (uint16_t i = 0; i < n; i++) out[i] = l.color;
      break;
    case LightMode::Off:
      for (uint16_t i = 0; i < n; i++) out[i] = {0, 0, 0};
      break;
    case LightMode::Custom:
      for (uint16_t i = 0; i < n; i++) out[i] = i < LED_COUNT ? l.pixels[i] : Rgb{0, 0, 0};
      break;
    case LightMode::Chase: {
      for (uint16_t i = 0; i < n; i++) out[i] = {0, 0, 0};
      uint32_t head = uint32_t(effects_chase_pos(l, now_ms, n) / 100);
      out[head] = l.color;
      bool rev = l.chase_dir < 0;  // the tail trails behind the head
      for (uint32_t k = 1; k <= 4; k++) {
        uint32_t idx = rev ? (head + k) % n : (head + n - k % n) % n;
        if (idx != head) out[idx] = scale(l.color, 5 - k, 5);
      }
      break;
    }
    case LightMode::Rainbow:
      for (uint16_t i = 0; i < n; i++) {
        uint32_t hue = (uint32_t(i) * 256 / n + now_ms * speed / 20) & 0xFF;
        out[i] = hsv_to_rgb(uint8_t(hue));
      }
      break;
    case LightMode::Pulse: {
      uint32_t period = 4000 / speed;
      if (period == 0) period = 1;
      uint32_t ph = (now_ms % period) * 1000 / period;           // 0..999
      uint32_t tri = ph < 500 ? ph * 2 : (1000 - ph) * 2;        // 0..1000
      uint32_t level = 100 + tri * 900 / 1000;                   // 100..1000
      Rgb c = scale(l.color, level, 1000);
      for (uint16_t i = 0; i < n; i++) out[i] = c;
      break;
    }
  }
}

void effects_render_turbo(uint32_t now_ms, Rgb* out, uint16_t n) {
  if (n == 0) return;
  for (uint16_t i = 0; i < n; i++) out[i] = {25, 0, 0};  // 10 % red
  static const Rgb kComet[8] = {{255, 255, 255}, {255, 220, 60}, {255, 180, 0}, {255, 130, 0},
                                {255, 80, 0},    {220, 40, 0},   {160, 15, 0},  {100, 0, 0}};
  uint32_t head = (now_ms * 3 * uint32_t(n) / 1000) % n;  // 3 turns per second
  for (uint32_t k = 0; k < 8 && k < n; k++) out[(head + n - k) % n] = kComet[k];
}
