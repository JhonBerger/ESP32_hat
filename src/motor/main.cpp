// ESP-motor: receives drive commands from ESP-LEDs by ESP-NOW and runs the
// drive (lib/drive: stub, or Pascal's drive_foc.cpp with -DDRIVE_FOC).
// No WiFi network of its own: station mode, not connected, fixed on LINK_CHANNEL.
// Stops the drive when no command arrived for LINK_TIMEOUT_MS.
// On-board LED (GPIO21, active low) is on while the link is alive.
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>

#include "config.h"
#include "drive_api.h"
#include "link_msg.h"
#include "radio.h"

static const int kUserLed = 21;
static LinkWatch watch = {false, 0};
static bool cmd_en = false;
static float cmd_set = 0.0f;
static uint8_t cmd_mode = DRIVE_MODE_SPEED;
static float cmd_duty = 0.0f;
static uint16_t seq = 0;

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // never block the loop when the PC keeps the USB port open but does not read
  delay(1500);
  Serial.println("ESP-motor boot");
  pinMode(kUserLed, OUTPUT);
  digitalWrite(kUserLed, HIGH);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_ps(WIFI_PS_NONE);  // radio always on, or ESP-NOW frames get lost
  esp_wifi_set_channel(LINK_CHANNEL, WIFI_SECOND_CHAN_NONE);
  bool ok = radio_begin(WIFI_IF_STA);
  Serial.printf("ESP-NOW link %s, channel %d, MAC %s\n", ok ? "up" : "FAILED", LINK_CHANNEL,
                WiFi.macAddress().c_str());
  drive_begin();
}

void loop() {
  uint32_t now = millis();
  LinkFrame f;
  while (radio_take(f)) {
    if (f.type == LINK_CMD) {
      cmd_en = f.en != 0;
      cmd_set = f.set_rad_s;
      cmd_mode = f.mode;
      cmd_duty = f.duty;
      link_watch_rx(watch, now);
    }
  }

  static bool was_alive = false;
  bool alive = link_alive(watch, now);
  if (alive != was_alive) {
    Serial.printf("link to ESP-LEDs %s\n", alive ? "up" : "LOST, drive off");
    digitalWrite(kUserLed, alive ? LOW : HIGH);
    was_alive = alive;
  }
  if (!alive) {
    cmd_en = false;
    cmd_set = 0.0f;
    cmd_mode = DRIVE_MODE_SPEED;
    cmd_duty = 0.0f;
  }

  drive_enable(cmd_en);
  if (cmd_mode == DRIVE_MODE_DUTY)
    drive_set_duty(cmd_duty);
  else
    drive_set_speed(cmd_set);
  drive_update(now);  // must not block (FOC loop)

  static uint32_t t_status = 0, t_log = 0;
  if (now - t_status >= STATUS_MS) {
    t_status = now;
    uint8_t buf[sizeof(LinkFrame)];
    size_t n = link_encode_status(seq++, drive_get_status(), buf, sizeof(buf));
    radio_send(buf, n);
  }
  if (now - t_log >= 2000) {
    t_log = now;
    DriveStatus d = drive_get_status();
    Serial.printf("en %d mode %s set %.2f act %.2f rad/s duty %.1f %%, rx %lu bad %lu tx_fail %lu\n", d.en,
                  d.mode == DRIVE_MODE_DUTY ? "duty" : "speed", d.set_rad_s, d.act_rad_s,
                  d.duty * 100.0f, (unsigned long)radio_rx_count(), (unsigned long)radio_rx_bad(),
                  (unsigned long)radio_tx_fail());
  }
}
