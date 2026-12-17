#pragma once
#include "hat_state.h"

// Renders one frame at full colour scale; brightness is applied by the LED driver.
void effects_render(const LightState& l, uint32_t now_ms, Rgb* out, uint16_t n);
// Chase head position in 1/100 LED, 0 .. n*100-1.
int32_t effects_chase_pos(const LightState& l, uint32_t now_ms, uint16_t n);
// Turbo overlay: 8-LED comet (white head, yellow, orange, red tail), 3 turns per second,
// rest dim red. Full colour scale; main shows it at brightness 255.
void effects_render_turbo(uint32_t now_ms, Rgb* out, uint16_t n);
