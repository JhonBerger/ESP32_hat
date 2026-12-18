// Drive on ESP-motor for both motors, only the selected one runs (-DDRIVE_MOTOR, env motor).
//  - MOTOR_DC: brushed motor on one low-side switch, LEDC PWM on DC_PWM_PIN, duty = speed in % / 100.
//  - MOTOR_BLDC: DYS BGM2208-70 on a SimpleFOC Mini (DRV8316), 3PWM, open-loop velocity, no encoder.
//    100 % speed = BLDC_MAX_RAD_S mechanical, voltage limited by BLDC_VOLTAGE_LIMIT.
// Open loop and unidirectional. The actual speed ramps toward the set speed at
// DRIVE_RAMP_PCT_PER_S, up and down; on a motor change it drops to 0 at once.
#ifdef DRIVE_MOTOR
#include <Arduino.h>
#include <SimpleFOC.h>
#include <math.h>

#include "config.h"
#include "drive_api.h"

static const uint32_t kMaxDuty = (1u << DC_PWM_BITS) - 1u;
static const float kActMinPct = 0.5f;  // below this the BLDC is switched off

static bool g_en;
static float g_set, g_act;
static uint32_t g_last_ms;
static bool g_have_last;
static uint8_t g_motor = MOTOR_DC;
static float g_vbat = NAN;
static uint32_t g_t_vbat;
static bool g_bldc_on = false;
static bool g_lowbat = false;      // latched below VBAT_CUTOFF_V, cleared above VBAT_RESUME_V
static bool g_low_timing = false;
static uint32_t g_low_since;

static BLDCDriver3PWM driver(BLDC_IN1_PIN, BLDC_IN2_PIN, BLDC_IN3_PIN, BLDC_EN_PIN);
static BLDCMotor motor(BLDC_POLE_PAIRS);

static void write_duty(float frac) {
  if (frac > 1.0f) frac = 1.0f;
  if (frac < 0.0f) frac = 0.0f;
  ledcWrite(DC_PWM_PIN, uint32_t(frac * float(kMaxDuty) + 0.5f));
}

static void bldc_off() {
  if (g_bldc_on) {
    motor.disable();  // EN low: no holding current, no heat
    g_bldc_on = false;
  }
}

static void read_vbat() {
  float v = float(analogReadMilliVolts(VSENSE_PIN)) * VSENSE_FACTOR / 1000.0f;
  g_vbat = v < 3.0f ? NAN : v;  // Mini not powered
  if (!isnan(g_vbat)) {
    // keep the voltage-to-duty scaling right as the battery runs down (8.4 V full, 6.0 V empty)
    driver.voltage_power_supply = g_vbat;
    driver.voltage_limit = g_vbat;
  }
}

void drive_begin() {
  pinMode(BLDC_EN_PIN, OUTPUT);
  digitalWrite(BLDC_EN_PIN, LOW);  // first: power stage off
  g_en = false;
  g_set = 0.0f;
  g_act = 0.0f;
  g_have_last = false;
  g_motor = MOTOR_DC;
  g_bldc_on = false;

  bool ok = ledcAttach(DC_PWM_PIN, DC_PWM_HZ, DC_PWM_BITS);
  ledcWrite(DC_PWM_PIN, 0);
  Serial.printf("DC drive: PWM GPIO%d %d Hz %d bit %s\n", DC_PWM_PIN, DC_PWM_HZ, DC_PWM_BITS,
                ok ? "ok" : "FAILED");

  driver.voltage_power_supply = BLDC_SUPPLY_V;
  driver.voltage_limit = BLDC_SUPPLY_V;
  driver.pwm_frequency = BLDC_PWM_HZ;
  int r = driver.init();
  Serial.printf("BLDC driver init: %s\n", r ? "ok" : "FAILED");
  motor.linkDriver(&driver);
  motor.controller = MotionControlType::velocity_openloop;
  motor.voltage_limit = BLDC_VOLTAGE_LIMIT;
  motor.velocity_limit = BLDC_MAX_RAD_S;
  r = motor.init();
  Serial.printf("BLDC motor init: %s\n", r ? "ok" : "FAILED");
  r = motor.initFOC();  // no sensor: no alignment move, only sets the motor status (as the SimpleFOC Mini example)
  Serial.printf("BLDC initFOC (open loop): %s\n", r ? "ok" : "FAILED");
  motor.disable();
  pinMode(VSENSE_PIN, INPUT);
  read_vbat();
  g_t_vbat = millis();
}

void drive_enable(bool on) { g_en = on; }

void drive_select(uint8_t m) {
  if (m > MOTOR_BLDC || m == g_motor) return;
  g_motor = m;
  g_act = 0.0f;
  write_duty(0.0f);
  bldc_off();
}

void drive_set_speed(float pct) {
  if (!(pct > 0.0f)) pct = 0.0f;  // unidirectional, also catches NAN
  if (pct > DRIVE_MAX_PCT) pct = DRIVE_MAX_PCT;
  g_set = pct;
}

void drive_update(uint32_t now_ms) {
  if (uint32_t(now_ms - g_t_vbat) >= STATUS_MS) {
    g_t_vbat = now_ms;
    read_vbat();
    if (!isnan(g_vbat)) {
      if (!g_lowbat) {
        if (g_vbat < VBAT_CUTOFF_V) {
          if (!g_low_timing) {
            g_low_timing = true;
            g_low_since = now_ms;
          } else if (uint32_t(now_ms - g_low_since) >= VBAT_CUTOFF_MS) {
            g_lowbat = true;
            Serial.printf("battery low %.2f V: motors off until > %.1f V\n", g_vbat, VBAT_RESUME_V);
          }
        } else {
          g_low_timing = false;
        }
      } else if (g_vbat > VBAT_RESUME_V) {
        g_lowbat = false;
        g_low_timing = false;
        Serial.printf("battery ok again %.2f V\n", g_vbat);
      }
    }
  }
  if (!g_have_last) {
    g_last_ms = now_ms;
    g_have_last = true;
    return;
  }
  float dt = float(uint32_t(now_ms - g_last_ms)) / 1000.0f;
  g_last_ms = now_ms;
  if (g_lowbat) g_act = 0.0f;  // stop at once, no ramp down
  float target = (g_en && !g_lowbat) ? g_set : 0.0f;
  float step = DRIVE_RAMP_PCT_PER_S * dt;
  float diff = target - g_act;
  if (fabsf(diff) <= step)
    g_act = target;
  else
    g_act += diff > 0 ? step : -step;

  if (g_motor == MOTOR_DC) {
    write_duty(g_act / DRIVE_MAX_PCT);
  } else {
    write_duty(0.0f);
    if (g_en && g_act > kActMinPct) {
      if (!g_bldc_on) {
        motor.enable();
        g_bldc_on = true;
      }
      // SimpleFOC >= 2.4: move() only computes the set point, loopFOC() writes the phase voltages
      motor.loopFOC();
      motor.move(BLDC_DIR_SIGN * (g_act / DRIVE_MAX_PCT) * BLDC_MAX_RAD_S);  // open loop integrates time
    } else {
      bldc_off();
    }
  }
}

DriveStatus drive_get_status() { return {g_en, g_set, g_act, g_vbat, true, g_motor}; }
#endif
