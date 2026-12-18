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
#define LINK_VERSION 4

enum LinkType : uint8_t { LINK_CMD = 1, LINK_STATUS = 2 };

struct __attribute__((packed)) LinkFrame {
  uint32_t magic;
  uint8_t version;
  uint8_t type;      // LinkType
  uint16_t seq;
  uint8_t en;        // drive enabled
  uint8_t motor;     // CMD: motor to drive; STATUS: motor the drive applies (MOTOR_DC / MOTOR_BLDC)
  float set_pct;     // CMD: target speed in %; STATUS: speed the drive was given
  float act_pct;     // STATUS only: speed applied (= duty in %), 0 in CMD
  float vbat;        // STATUS only, NAN if unknown
};

size_t link_encode_cmd(uint16_t seq, bool en, uint8_t motor, float set_pct, uint8_t* buf, size_t cap);
size_t link_encode_status(uint16_t seq, const DriveStatus& d, uint8_t* buf, size_t cap);
// False for wrong length, magic, version or type, and for a CMD with a non-finite
// set_pct. A CMD set_pct is clamped to 0..DRIVE_MAX_PCT and forced to 0 if en is false.
bool link_decode(const uint8_t* buf, size_t len, LinkFrame& out);

// Liveness of the link: alive while the last valid frame is at most
// LINK_TIMEOUT_MS old (wrap-safe). Never alive before the first frame.
struct LinkWatch {
  bool seen;
  uint32_t last_ms;
};
void link_watch_rx(LinkWatch& w, uint32_t now_ms);
bool link_alive(const LinkWatch& w, uint32_t now_ms);
