#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "config.h"
#include "drive_api.h"
#include "effects.h"
#include "hat_state.h"
#include "leds.h"
#include "net.h"
#include "radio.h"
#include "status.h"

static HatState state;
static Preferences prefs;  // NVS namespace "hat": settings that survive power-off
static bool saved_chase_rev = false;
static QueueHandle_t cmd_queue;
static Rgb frame[LED_COUNT];

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // never block the loop when the PC keeps the USB port open but does not read
  delay(1500);
  Serial.println("ESP-LEDs boot");
  state_init(state);
  prefs.begin("hat", false);
  state.chase_rev = saved_chase_rev = prefs.getBool("chase_rev", false);
  Serial.printf("setting chase_rev = %d\n", state.chase_rev);
  cmd_queue = xQueueCreate(16, sizeof(Command));
  leds_begin();
  net_begin(cmd_queue);
  drive_begin();  // after the AP: ESP-NOW needs WiFi running
}

void loop() {
  uint32_t now = millis();
  net_poll();

  Command cmd;
  while (xQueueReceive(cmd_queue, &cmd, 0) == pdTRUE) {
    state_apply(state, cmd, now);
  }
  if (state.chase_rev != saved_chase_rev) {
    prefs.putBool("chase_rev", state.chase_rev);
    saved_chase_rev = state.chase_rev;
    Serial.printf("setting chase_rev = %d saved\n", state.chase_rev);
  }
  state_follow_drive(state, now);
  if (state_watchdog(state, now)) {
    Serial.println("watchdog: no command for WATCHDOG_MS, drive disabled");
  }
  // Every pass: turbo expiry and the watchdog both change the target without a command.
  drive_enable(state.drive.en);
  if (state.drive.mode == DRIVE_MODE_DUTY)
    drive_set_duty(state_drive_duty(state));
  else
    drive_set_speed(state_drive_target(state, now));
  drive_update(now);

  static uint32_t t_radio_log = 0;
  if (now - t_radio_log >= 2000) {
    t_radio_log = now;
    Serial.printf("radio rx %lu bad %lu tx_fail %lu\n", (unsigned long)radio_rx_count(),
                  (unsigned long)radio_rx_bad(), (unsigned long)radio_tx_fail());
  }

  static uint32_t t_frame = 0, t_status = 0;
  if (now - t_frame >= FRAME_MS) {
    t_frame = now;
    // Off stays dark, also during turbo.
    if (state_turbo_active(state, now) && state.light.mode != LightMode::Off) {
      effects_render_turbo(now, frame, LED_COUNT);
      leds_show(frame, 255);
    } else {
      effects_render(state.light, now, frame, LED_COUNT);
      leds_show(frame, state.light.bri);
    }
  }

  bool snapshot = net_take_new_client();
  if (snapshot || state.pixels_dirty || now - t_status >= STATUS_MS) {
    t_status = now;
    char buf[1024];
    size_t n = encode_status(state, drive_get_status(), snapshot || state.pixels_dirty,
                             net_clients(), buf, sizeof(buf), now);
    if (n > 0) net_broadcast(buf, n);
    state.pixels_dirty = false;
  }
  delay(1);
}
