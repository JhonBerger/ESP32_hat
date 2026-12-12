#pragma once
#include "hat_state.h"

// Renders one frame at full colour scale; brightness is applied by the LED driver.
void effects_render(const LightState& l, uint32_t now_ms, Rgb* out, uint16_t n);
// Turbo overlay: 8-LED comet (white head, yellow, orange, red tail), 3 turns per second,
// rest dim red. Full colour scale; main shows it at brightness 255.
void effects_render_turbo(uint32_t now_ms, Rgb* out, uint16_t n);
