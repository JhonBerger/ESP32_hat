#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "config.h"
#include "drive_api.h"
#include "effects.h"
#include "hat_state.h"
#include "leds.h"
#include "net.h"
#include "status.h"

static HatState state;
static QueueHandle_t cmd_queue;
static Rgb frame[LED_COUNT];

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("hat boot");
  state_init(state);
  cmd_queue = xQueueCreate(16, sizeof(Command));
  leds_begin();
  drive_begin();
  net_begin(cmd_queue);
}

void loop() {
  uint32_t now = millis();
  net_poll();

  Command cmd;
  while (xQueueReceive(cmd_queue, &cmd, 0) == pdTRUE) {
    state_apply(state, cmd, now);
    if (cmd.type == CmdType::Drive || cmd.type == CmdType::Stop) {
      drive_enable(state.drive.en);
      drive_set_speed(state.drive.speed);
    }
  }
  if (state_watchdog(state, now)) {
    drive_enable(false);
    drive_set_speed(0);
    Serial.println("watchdog: no command for WATCHDOG_MS, drive disabled");
  }
  drive_update(now);

  static uint32_t t_frame = 0, t_status = 0;
  if (now - t_frame >= FRAME_MS) {
    t_frame = now;
    effects_render(state.light, now, frame, LED_COUNT);
    leds_show(frame, state.light.bri);
  }

  bool snapshot = net_take_new_client();
  if (snapshot || state.pixels_dirty || now - t_status >= STATUS_MS) {
    t_status = now;
    char buf[1024];
    size_t n = encode_status(state, drive_get_status(), snapshot || state.pixels_dirty,
                             net_clients(), buf, sizeof(buf));
    if (n > 0) net_broadcast(buf, n);
    state.pixels_dirty = false;
  }
  delay(1);
}
