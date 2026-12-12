#pragma once
#include "hat_state.h"

// Renders one frame at full colour scale; brightness is applied by the LED driver.
void effects_render(const LightState& l, uint32_t now_ms, Rgb* out, uint16_t n);
