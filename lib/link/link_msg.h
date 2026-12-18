#pragma once
#include <stddef.h>
#include <stdint.h>

#include "config.h"
#include "hat_types.h"

// Radio link between ESP-LEDs (phone page, LED ring) and ESP-motor (FOC drive).
// ESP-NOW broadcast on WiFi channel LINK_CHANNEL; one fixed-size binary frame.
// ESP-LEDs sends LINK_CMD every LINK_PERIOD_MS and on every change;
// ESP-motor answers with LINK_STATUS every STATUS_MS.
// Pure code (no Arduino), tested on the host in test/test_link.

#define LINK_MAGIC 0x4D4E5448u  // "HTNM" little endian
#define LINK_VERSION 2

enum LinkType : uint8_t { LINK_CMD = 1, LINK_STATUS = 2 };

struct __attribute__((packed)) LinkFrame {
  uint32_t magic;
  uint8_t version;
  uint8_t type;      // LinkType
  uint16_t seq;
  uint8_t en;        // drive enabled
  float set_rad_s;   // CMD: target speed; STATUS: speed the drive was given
  float act_rad_s;   // STATUS only (0 in CMD)
  float vbat;        // STATUS only, NAN if unknown
  uint8_t mode;      // DRIVE_MODE_SPEED or DRIVE_MODE_DUTY
  float duty;        // CMD: open-loop duty 0..1; STATUS: duty applied
};

size_t link_encode_cmd(uint16_t seq, bool en, uint8_t mode, float speed_rad_s, float duty,
                       uint8_t* buf, size_t cap);
size_t link_encode_status(uint16_t seq, const DriveStatus& d, uint8_t* buf, size_t cap);
// False for wrong length, magic, version or type, and for a CMD with a non-finite
// speed or duty or a mode above 1. A CMD speed is clamped to +-DRIVE_MAX_RAD_S,
// a CMD duty to 0..1; both are forced to 0 if en is false.
bool link_decode(const uint8_t* buf, size_t len, LinkFrame& out);

// Liveness of the link: alive while the last valid frame is at most
// LINK_TIMEOUT_MS old (wrap-safe). Never alive before the first frame.
struct LinkWatch {
  bool seen;
  uint32_t last_ms;
};
void link_watch_rx(LinkWatch& w, uint32_t now_ms);
bool link_alive(const LinkWatch& w, uint32_t now_ms);
