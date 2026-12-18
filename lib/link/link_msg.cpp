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

size_t link_encode_cmd(uint16_t seq, bool en, uint8_t mode, float speed_rad_s, float duty,
                       uint8_t* buf, size_t cap) {
  LinkFrame f = head(LINK_CMD, seq);
  f.en = en ? 1 : 0;
  f.set_rad_s = speed_rad_s;
  f.act_rad_s = 0.0f;
  f.vbat = NAN;
  f.mode = mode;
  f.duty = duty;
  return put(f, buf, cap);
}

size_t link_encode_status(uint16_t seq, const DriveStatus& d, uint8_t* buf, size_t cap) {
  LinkFrame f = head(LINK_STATUS, seq);
  f.en = d.en ? 1 : 0;
  f.set_rad_s = d.set_rad_s;
  f.act_rad_s = d.act_rad_s;
  f.vbat = d.vbat;
  f.mode = d.mode;
  f.duty = d.duty;
  return put(f, buf, cap);
}

bool link_decode(const uint8_t* buf, size_t len, LinkFrame& out) {
  if (!buf || len != sizeof(LinkFrame)) return false;
  LinkFrame f;
  memcpy(&f, buf, sizeof(f));
  if (f.magic != LINK_MAGIC || f.version != LINK_VERSION) return false;
  if (f.type != LINK_CMD && f.type != LINK_STATUS) return false;
  if (f.type == LINK_CMD) {
    if (!isfinite(f.set_rad_s) || !isfinite(f.duty) || f.mode > DRIVE_MODE_DUTY) return false;
    if (f.duty > 1.0f) f.duty = 1.0f;
    if (f.duty < 0.0f) f.duty = 0.0f;
    if (f.set_rad_s > DRIVE_MAX_RAD_S) f.set_rad_s = DRIVE_MAX_RAD_S;
    if (f.set_rad_s < -DRIVE_MAX_RAD_S) f.set_rad_s = -DRIVE_MAX_RAD_S;
    if (!f.en) {
      f.set_rad_s = 0.0f;
      f.duty = 0.0f;
    }
  } else {
    if (!isfinite(f.set_rad_s)) f.set_rad_s = 0.0f;
    if (!isfinite(f.act_rad_s)) f.act_rad_s = 0.0f;
    if (!isfinite(f.duty)) f.duty = 0.0f;
    if (f.mode > DRIVE_MODE_DUTY) f.mode = DRIVE_MODE_SPEED;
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
