#if !defined(DRIVE_FOC) && !defined(DRIVE_REMOTE) && !defined(DRIVE_MOTOR)
#include <math.h>

#include "config.h"
#include "drive_api.h"

// Simulated drive: the actual speed (percent) ramps toward the set speed at
// DRIVE_RAMP_PCT_PER_S, up and down. No PWM.
static bool g_en;
static float g_set, g_act;
static uint32_t g_last_ms;
static bool g_have_last;
static uint8_t g_motor = MOTOR_DC;

void drive_begin() {
  g_en = false;
  g_set = 0.0f;
  g_act = 0.0f;
  g_have_last = false;
  g_motor = MOTOR_DC;
}

void drive_enable(bool on) { g_en = on; }

void drive_select(uint8_t motor) {
  if (motor > MOTOR_BLDC || motor == g_motor) return;
  g_motor = motor;
  g_act = 0.0f;
}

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
}

DriveStatus drive_get_status() { return {g_en, g_set, g_act, NAN, true, g_motor}; }
#endif
