#pragma once
#include <stdint.h>

#include "hat_types.h"

// Fixed interface between the hat firmware and the drive (open loop, unidirectional, speed in percent).
// Implementations: drive_stub.cpp (default), drive_foc.cpp (-DDRIVE_FOC, on ESP-motor)
// or src/leds/drive_remote.cpp (-DDRIVE_REMOTE, on ESP-LEDs: forwards to ESP-motor).
// None of these may block; drive_update() is called on every loop() pass.
void drive_begin();
void drive_update(uint32_t now_ms);
void drive_enable(bool on);
void drive_set_speed(float pct);    // percent 0..100 (= duty), negative is clamped to 0
DriveStatus drive_get_status();     // vbat is NAN if unknown
