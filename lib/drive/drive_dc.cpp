// Test drive for a brushed DC motor (or an LED) on one low-side NPN/MOSFET switch,
// used until Pascal's FOC drive is ready. Build with -DDRIVE_DC (env motor_dc).
// PWM on DC_PWM_PIN, duty = |speed| / DRIVE_MAX_RAD_S. One switch cannot reverse
// the motor, so the sign of the set speed is ignored. The speed ramps at kAccel
// as in the stub, so the motor starts softly and the page shows the ramp.
// Duty mode (open loop): the duty from drive_set_duty goes straight to the PWM,
// slewed at DUTY_SLEW_PER_S.
#ifdef DRIVE_DC
#include <Arduino.h>
#include <math.h>

#include "config.h"
#include "drive_api.h"

static const float kAccel = 4.0f;  // rad/s^2
static const uint32_t kMaxDuty = (1u << DC_PWM_BITS) - 1u;
static bool g_en;
static float g_set, g_act;
static uint8_t g_mode;
static float g_duty_set, g_duty_act;  // duty mode: target and applied (slewed)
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
  g_mode = DRIVE_MODE_SPEED;
  g_duty_set = 0.0f;
  g_duty_act = 0.0f;
  g_have_last = false;
  bool ok = ledcAttach(DC_PWM_PIN, DC_PWM_HZ, DC_PWM_BITS);
  ledcWrite(DC_PWM_PIN, 0);
  Serial.printf("DC drive: PWM GPIO%d %d Hz %d bit %s\n", DC_PWM_PIN, DC_PWM_HZ, DC_PWM_BITS,
                ok ? "ok" : "FAILED");
}

void drive_enable(bool on) { g_en = on; }

void drive_set_speed(float rad_s) {
  if (g_mode == DRIVE_MODE_DUTY) {
    g_mode = DRIVE_MODE_SPEED;
    g_act = g_duty_act * DRIVE_MAX_RAD_S;
  }
  g_set = rad_s;
}

void drive_set_duty(float duty01) {
  if (!(duty01 > 0.0f)) duty01 = 0.0f;  // also catches NAN
  if (duty01 > 1.0f) duty01 = 1.0f;
  g_mode = DRIVE_MODE_DUTY;
  g_duty_set = duty01;
}

void drive_update(uint32_t now_ms) {
  if (!g_have_last) {
    g_last_ms = now_ms;
    g_have_last = true;
    return;
  }
  float dt = float(uint32_t(now_ms - g_last_ms)) / 1000.0f;
  g_last_ms = now_ms;
  if (g_mode == DRIVE_MODE_DUTY) {
    float target_d = g_en ? g_duty_set : 0.0f;
    float dstep = DUTY_SLEW_PER_S * dt;
    float dd = target_d - g_duty_act;
    if (fabsf(dd) <= dstep)
      g_duty_act = target_d;
    else
      g_duty_act += dd > 0 ? dstep : -dstep;
    g_act = g_duty_act * DRIVE_MAX_RAD_S;
    write_duty(g_duty_act);
    return;
  }
  float target = g_en ? g_set : 0.0f;
  float step = kAccel * dt;
  float diff = target - g_act;
  if (fabsf(diff) <= step)
    g_act = target;
  else
    g_act += diff > 0 ? step : -step;
  g_duty_act = fminf(fabsf(g_act) / DRIVE_MAX_RAD_S, 1.0f);
  write_duty(g_duty_act);
}

DriveStatus drive_get_status() {
  return {g_en, g_mode == DRIVE_MODE_DUTY ? 0.0f : g_set, g_act, NAN, true, g_mode, g_duty_act};
}
#endif
