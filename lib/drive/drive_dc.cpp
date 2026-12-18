// Drive for a brushed DC motor (or an LED) on one low-side NPN/MOSFET switch.
// Build with -DDRIVE_DC (env motor). PWM on DC_PWM_PIN, duty = speed in % / 100.
// Open loop and unidirectional. The actual speed ramps toward the set speed at
// DRIVE_RAMP_PCT_PER_S, up and down, so the motor starts softly.
#ifdef DRIVE_DC
#include <Arduino.h>
#include <math.h>

#include "config.h"
#include "drive_api.h"

static const uint32_t kMaxDuty = (1u << DC_PWM_BITS) - 1u;
static bool g_en;
static float g_set, g_act;
static uint32_t g_last_ms;
static bool g_have_last;

static void write_duty(float frac) {
  if (frac > 1.0f) frac = 1.0f;
  if (frac < 0.0f) frac = 0.0f;
  ledcWrite(DC_PWM_PIN, uint32_t(frac * float(kMaxDuty) + 0.5f));
}

void drive_begin() {
  g_en = false;
  g_set = 0.0f;
  g_act = 0.0f;
  g_have_last = false;
  bool ok = ledcAttach(DC_PWM_PIN, DC_PWM_HZ, DC_PWM_BITS);
  ledcWrite(DC_PWM_PIN, 0);
  Serial.printf("DC drive: PWM GPIO%d %d Hz %d bit %s\n", DC_PWM_PIN, DC_PWM_HZ, DC_PWM_BITS,
                ok ? "ok" : "FAILED");
}

void drive_enable(bool on) { g_en = on; }

void drive_set_speed(float pct) {
  if (!(pct > 0.0f)) pct = 0.0f;  // unidirectional, also catches NAN
  if (pct > DRIVE_MAX_PCT) pct = DRIVE_MAX_PCT;
  g_set = pct;
}

void drive_update(uint32_t now_ms) {
  if (!g_have_last) {
    g_last_ms = now_ms;
    g_have_last = true;
    return;
  }
  float dt = float(uint32_t(now_ms - g_last_ms)) / 1000.0f;
  g_last_ms = now_ms;
  float target = g_en ? g_set : 0.0f;
  float step = DRIVE_RAMP_PCT_PER_S * dt;
  float diff = target - g_act;
  if (fabsf(diff) <= step)
    g_act = target;
  else
    g_act += diff > 0 ? step : -step;
  write_duty(g_act / DRIVE_MAX_PCT);
}

DriveStatus drive_get_status() { return {g_en, g_set, g_act, NAN, true}; }
#endif
