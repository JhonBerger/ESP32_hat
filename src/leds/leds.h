#pragma once
#include <stdint.h>

#include "hat_types.h"

void leds_begin();
// Copies LED_COUNT colours to the ring, applies brightness and the power limit.
void leds_show(const Rgb* px, uint8_t bri);
