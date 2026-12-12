#pragma once
#include "hat_types.h"

// Parses one JSON text frame. Returns false for anything malformed or out of
// range that cannot be clamped. Numeric fields are clamped, never rejected.
bool parse_command(const char* json, size_t len, Command& out);
bool parse_hex_color(const char* s, Rgb& out);
void format_hex_color(Rgb c, char out[8]);
const char* light_mode_name(LightMode m);
