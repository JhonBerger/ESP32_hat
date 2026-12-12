#pragma once
#include <stdint.h>

#include "hat_types.h"

// Fixed interface between the hat firmware and the FOC drive.
// Implementations: drive_stub.cpp (default) or drive_foc.cpp (-DDRIVE_FOC).
// None of these may block; drive_update() is called on every loop() pass.
void drive_begin();
void drive_update(uint32_t now_ms);
void drive_enable(bool on);
void drive_set_speed(float rad_s);  // sign = direction
DriveStatus drive_get_status();     // vbat is NAN if unknown
