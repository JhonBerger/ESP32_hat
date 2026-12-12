#pragma once
#include "hat_state.h"

// Writes the status JSON into buf. Returns bytes written, 0 if it does not fit.
size_t encode_status(const HatState& s, const DriveStatus& d, bool with_pixels,
                     uint8_t clients, char* buf, size_t cap, uint32_t now_ms);
