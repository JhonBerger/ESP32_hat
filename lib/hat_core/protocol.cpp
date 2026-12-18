#include "protocol.h"

#include <ArduinoJson.h>
#include <math.h>
#include <string.h>

#include "config.h"

static int hex_val(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool parse_hex_color(const char* s, Rgb& out) {
  if (!s || s[0] != '#' || strlen(s) != 7) return false;
  int v[6];
  for (int i = 0; i < 6; i++) {
    v[i] = hex_val(s[i + 1]);
    if (v[i] < 0) return false;
  }
  out.r = uint8_t(v[0] * 16 + v[1]);
  out.g = uint8_t(v[2] * 16 + v[3]);
  out.b = uint8_t(v[4] * 16 + v[5]);
  return true;
}

void format_hex_color(Rgb c, char out[8]) {
  static const char* d = "0123456789ABCDEF";
  out[0] = '#';
  out[1] = d[c.r >> 4];
  out[2] = d[c.r & 15];
  out[3] = d[c.g >> 4];
  out[4] = d[c.g & 15];
  out[5] = d[c.b >> 4];
  out[6] = d[c.b & 15];
  out[7] = 0;
}

static const char* const kModeNames[] = {"solid", "chase", "rainbow", "pulse", "custom", "off"};

const char* light_mode_name(LightMode m) { return kModeNames[uint8_t(m)]; }

static bool parse_mode(const char* s, LightMode& m) {
  for (uint8_t i = 0; i < sizeof(kModeNames) / sizeof(kModeNames[0]); i++) {
    if (strcmp(s, kModeNames[i]) == 0) {
      m = LightMode(i);
      return true;
    }
  }
  return false;
}

static long clamp_l(double v, long lo, long hi) {
  if (isnan(v)) return lo;
  if (v < lo) return lo;
  if (v > hi) return hi;
  return long(v);
}

bool parse_command(const char* json, size_t len, Command& out) {
  JsonDocument doc;
  if (!json || deserializeJson(doc, json, len)) return false;
  if (!doc.is<JsonObject>()) return false;
  const char* t = doc["t"] | static_cast<const char*>(nullptr);
  if (!t) return false;

  Command c{};
  if (strcmp(t, "light") == 0) {
    c.type = CmdType::Light;
    if (!doc["mode"].isNull()) {
      const char* m = doc["mode"] | "";
      if (!parse_mode(m, c.mode)) return false;
      c.has_mode = true;
    }
    if (!doc["color"].isNull()) {
      const char* s = doc["color"] | "";
      if (!parse_hex_color(s, c.color)) return false;
      c.has_color = true;
    }
    if (!doc["bri"].isNull()) {
      if (!doc["bri"].is<double>()) return false;
      c.bri = uint8_t(clamp_l(doc["bri"].as<double>(), 0, 255));
      c.has_bri = true;
    }
    if (!doc["speed"].isNull()) {
      if (!doc["speed"].is<double>()) return false;
      c.speed = uint8_t(clamp_l(doc["speed"].as<double>(), 1, 10));
      c.has_speed = true;
    }
  } else if (strcmp(t, "pixel") == 0) {
    c.type = CmdType::Pixel;
    if (!doc["i"].is<double>()) return false;
    double i = doc["i"].as<double>();
    if (!(i >= 0 && i < LED_COUNT)) return false;
    c.pixel = uint16_t(i);
    const char* s = doc["color"] | "";
    if (!parse_hex_color(s, c.color)) return false;
    c.has_color = true;
  } else if (strcmp(t, "drive") == 0) {
    c.type = CmdType::Drive;
    if (!doc["en"].is<bool>() || !doc["speed"].is<double>()) return false;
    c.drive_en = doc["en"].as<bool>();
    double v = doc["speed"].as<double>();
    if (isnan(v)) return false;
    if (v > DRIVE_MAX_RAD_S) v = DRIVE_MAX_RAD_S;
    if (v < -DRIVE_MAX_RAD_S) v = -DRIVE_MAX_RAD_S;
    c.drive_speed = float(v);
  } else if (strcmp(t, "duty") == 0) {
    c.type = CmdType::Duty;
    if (!doc["en"].is<bool>() || !doc["duty"].is<double>()) return false;
    c.drive_en = doc["en"].as<bool>();
    double v = doc["duty"].as<double>();
    if (isnan(v)) return false;
    if (v > 100.0) v = 100.0;
    if (v < 0.0) v = 0.0;
    c.drive_duty = float(v / 100.0);
  } else if (strcmp(t, "stop") == 0) {
    c.type = CmdType::Stop;
  } else if (strcmp(t, "turbo") == 0) {
    c.type = CmdType::Turbo;
  } else if (strcmp(t, "config") == 0) {
    c.type = CmdType::Config;
    if (!doc["chase_rev"].isNull()) {
      if (!doc["chase_rev"].is<bool>()) return false;
      c.chase_rev = doc["chase_rev"].as<bool>();
      c.has_chase_rev = true;
    }
  } else if (strcmp(t, "ping") == 0) {
    c.type = CmdType::Ping;
  } else {
    return false;
  }
  out = c;
  return true;
}
