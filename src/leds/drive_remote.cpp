// drive_api.h on ESP-LEDs: the drive runs on ESP-motor. Commands go out by
// ESP-NOW (lib/radio) every LINK_PERIOD_MS and on every change; the status
// comes back from ESP-motor. Call drive_begin() after the WiFi AP is up.
#ifdef DRIVE_REMOTE
#include <Arduino.h>
#include <WiFi.h>
#include <math.h>

#include "config.h"
#include "drive_api.h"
#include "link_msg.h"
#include "radio.h"

static bool g_en = false, g_sent_en = false;
static float g_set = 0.0f, g_sent_set = 0.0f;
static uint8_t g_motor = MOTOR_DC, g_sent_motor = MOTOR_DC;
static uint16_t g_seq = 0;
static uint32_t g_t_send = 0;
static bool g_radio_ok = false, g_was_alive = false;
static LinkWatch g_watch = {false, 0};
static LinkFrame g_remote;

void drive_begin() {
  g_radio_ok = radio_begin(WIFI_IF_AP);
  Serial.printf("ESP-NOW link %s, channel %d, MAC %s\n", g_radio_ok ? "up" : "FAILED",
                WiFi.channel(), WiFi.softAPmacAddress().c_str());
  g_remote.act_pct = 0.0f;
  g_remote.vbat = NAN;
}

void drive_enable(bool on) { g_en = on; }

void drive_select(uint8_t motor) {
  if (motor <= MOTOR_BLDC) g_motor = motor;
}

void drive_set_speed(float pct) {
  if (!(pct > 0.0f)) pct = 0.0f;  // unidirectional, also catches NAN
  if (pct > DRIVE_MAX_PCT) pct = DRIVE_MAX_PCT;
  g_set = pct;
}

void drive_update(uint32_t now_ms) {
  LinkFrame f;
  while (radio_take(f)) {
    if (f.type == LINK_STATUS) {
      g_remote = f;
      link_watch_rx(g_watch, now_ms);
    }
  }
  bool alive = link_alive(g_watch, now_ms);
  if (alive != g_was_alive) {
    Serial.printf("link to ESP-motor %s\n", alive ? "up" : "LOST");
    g_was_alive = alive;
  }

  if (!g_radio_ok) return;
  float set = g_en ? g_set : 0.0f;
  bool changed = (g_en != g_sent_en) || (g_motor != g_sent_motor) || (set != g_sent_set);
  uint32_t gap = uint32_t(now_ms - g_t_send);
  if (gap >= LINK_PERIOD_MS || (changed && gap >= LINK_MIN_GAP_MS)) {
    uint8_t buf[sizeof(LinkFrame)];
    size_t n = link_encode_cmd(g_seq++, g_en, g_motor, set, buf, sizeof(buf));
    radio_send(buf, n);
    g_t_send = now_ms;
    g_sent_en = g_en;
    g_sent_motor = g_motor;
    g_sent_set = set;
  }
}

// en and set are what the phone asked for, so the page keeps its state while
// ESP-motor is away; act (the applied duty in %) and vbat come from ESP-motor, link says if it answers.
DriveStatus drive_get_status() {
  bool alive = link_alive(g_watch, millis());
  return {g_en,
          g_set,
          alive ? g_remote.act_pct : 0.0f,
          alive ? g_remote.vbat : NAN,
          alive,
          alive ? g_remote.motor : g_motor};
}
#endif
