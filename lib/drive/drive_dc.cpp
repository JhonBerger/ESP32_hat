// Test drive for a brushed DC motor (or an LED) on one low-side NPN/MOSFET switch,
// used until Pascal's FOC drive is ready. Build with -DDRIVE_DC (env motor_dc).
// PWM on DC_PWM_PIN, duty = |speed| / DRIVE_MAX_RAD_S. One switch cannot reverse
// the motor, so the sign of the set speed is ignored. The speed ramps at kAccel
// as in the stub, so the motor starts softly and the page shows the ramp.
#ifdef DRIVE_DC
#include <Arduino.h>
#include <math.h>

#include "config.h"
#include "drive_api.h"

static const float kAccel = 4.0f;  // rad/s^2
static const uint32_t kMaxDuty = (1u << DC_PWM_BITS) - 1u;
static bool g_en;
static float g_set, g_act;
static uint32_t g_last_ms;
static bool g_have_last;

static void write_duty(float act) {
  float frac = fabsf(act) / DRIVE_MAX_RAD_S;
  if (frac > 1.0f) frac = 1.0f;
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
  write_duty(g_act);
}

DriveStatus drive_get_status() { return {g_en, g_set, g_act, NAN, true}; }
#endif
