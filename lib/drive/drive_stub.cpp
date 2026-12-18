#if !defined(DRIVE_FOC) && !defined(DRIVE_REMOTE) && !defined(DRIVE_DC)
#include <math.h>

#include "drive_api.h"

// Simulated drive: the actual speed ramps toward the set speed at 4 rad/s^2.
static const float kAccel = 4.0f;
static bool g_en;
static float g_set, g_act;
static uint32_t g_last_ms;
static bool g_have_last;

void drive_begin() {
  g_en = false;
  g_set = 0.0f;
  g_act = 0.0f;
  g_have_last = false;
}

void drive_enable(bool on) { g_en = on; }

void drive_set_speed(float rad_s) { g_set = rad_s; }

void drive_update(uint32_t now_ms) {
  if (!g_have_last) {
    g_last_ms = now_ms;
    g_have_last = true;
    return;
  }
  float dt = float(uint32_t(now_ms - g_last_ms)) / 1000.0f;
  g_last_ms = now_ms;
  float target = g_en ? g_set : 0.0f;
  float step = kAccel * dt;
  float diff = target - g_act;
  if (fabsf(diff) <= step)
    g_act = target;
  else
    g_act += diff > 0 ? step : -step;
}

DriveStatus drive_get_status() { return {g_en, g_set, g_act, NAN, true}; }
#endif
