#include "link_msg.h"

#include <math.h>
#include <string.h>

static size_t put(const LinkFrame& f, uint8_t* buf, size_t cap) {
  if (!buf || cap < sizeof(LinkFrame)) return 0;
  memcpy(buf, &f, sizeof(LinkFrame));
  return sizeof(LinkFrame);
}

static LinkFrame head(uint8_t type, uint16_t seq) {
  LinkFrame f;
  memset(&f, 0, sizeof(f));
  f.magic = LINK_MAGIC;
  f.version = LINK_VERSION;
  f.type = type;
  f.seq = seq;
  return f;
}

size_t link_encode_cmd(uint16_t seq, bool en, uint8_t motor, float set_pct, uint8_t* buf, size_t cap) {
  LinkFrame f = head(LINK_CMD, seq);
  f.en = en ? 1 : 0;
  f.motor = motor;
  f.set_pct = set_pct;
  f.act_pct = 0.0f;
  f.vbat = NAN;
  return put(f, buf, cap);
}

size_t link_encode_status(uint16_t seq, const DriveStatus& d, uint8_t* buf, size_t cap) {
  LinkFrame f = head(LINK_STATUS, seq);
  f.en = d.en ? 1 : 0;
  f.motor = d.motor;
  f.set_pct = d.set_pct;
  f.act_pct = d.act_pct;
  f.vbat = d.vbat;
  return put(f, buf, cap);
}

bool link_decode(const uint8_t* buf, size_t len, LinkFrame& out) {
  if (!buf || len != sizeof(LinkFrame)) return false;
  LinkFrame f;
  memcpy(&f, buf, sizeof(f));
  if (f.magic != LINK_MAGIC || f.version != LINK_VERSION) return false;
  if (f.type != LINK_CMD && f.type != LINK_STATUS) return false;
  if (f.motor > MOTOR_BLDC) return false;
  if (f.type == LINK_CMD) {
    if (!isfinite(f.set_pct)) return false;
    if (f.set_pct > DRIVE_MAX_PCT) f.set_pct = DRIVE_MAX_PCT;
    if (f.set_pct < 0.0f) f.set_pct = 0.0f;
    if (!f.en) f.set_pct = 0.0f;
  } else {
    if (!isfinite(f.set_pct)) f.set_pct = 0.0f;
    if (!isfinite(f.act_pct)) f.act_pct = 0.0f;
  }
  out = f;
  return true;
}

void link_watch_rx(LinkWatch& w, uint32_t now_ms) {
  w.seen = true;
  w.last_ms = now_ms;
}

bool link_alive(const LinkWatch& w, uint32_t now_ms) {
  return w.seen && uint32_t(now_ms - w.last_ms) <= LINK_TIMEOUT_MS;
}
