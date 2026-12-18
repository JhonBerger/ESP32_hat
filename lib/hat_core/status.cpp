#include "status.h"

#include <ArduinoJson.h>
#include <math.h>

#include "protocol.h"

size_t encode_status(const HatState& s, const DriveStatus& d, bool with_pixels,
                     uint8_t clients, char* buf, size_t cap, uint32_t now_ms) {
  JsonDocument doc;
  char hex[8];
  doc["t"] = "status";
  JsonObject light = doc["light"].to<JsonObject>();
  light["mode"] = light_mode_name(s.light.mode);
  format_hex_color(s.light.color, hex);
  light["color"] = hex;  // copied into the document
  light["bri"] = s.light.bri;
  light["speed"] = s.light.speed;
  light["dir"] = s.light.chase_dir < 0 ? -1 : 1;
  if (with_pixels) {
    JsonArray px = doc["pixels"].to<JsonArray>();
    for (int i = 0; i < LED_COUNT; i++) {
      format_hex_color(s.light.pixels[i], hex);
      px.add(hex);
    }
  }
  JsonObject dr = doc["drive"].to<JsonObject>();
  dr["en"] = d.en;
  dr["set"] = roundf(d.set_pct * 10.0f) / 10.0f;  // percent, one decimal
  dr["act"] = roundf(d.act_pct * 10.0f) / 10.0f;
  dr["link"] = d.link;
  dr["motor"] = d.motor == MOTOR_BLDC ? "bldc" : "dc";
  if (isnan(d.vbat))
    dr["vbat"] = nullptr;
  else
    dr["vbat"] = d.vbat;
  doc["turbo"] = state_turbo_active(s, now_ms);
  doc["config"]["chase_rev"] = s.chase_rev;
  doc["clients"] = clients;
  if (cap == 0 || measureJson(doc) + 1 > cap) return 0;
  return serializeJson(doc, buf, cap);
}
