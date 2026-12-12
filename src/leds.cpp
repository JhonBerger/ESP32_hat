#include "leds.h"

#include <FastLED.h>

#include "config.h"

static CRGB ring[LED_COUNT];

void leds_begin() {
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(ring, LED_COUNT);
  FastLED.setMaxPowerInVoltsAndMilliamps(LED_VOLTS, LED_MAX_MA);
  FastLED.clear(true);
}

void leds_show(const Rgb* px, uint8_t bri) {
  for (uint16_t i = 0; i < LED_COUNT; i++) ring[i] = CRGB(px[i].r, px[i].g, px[i].b);
  FastLED.setBrightness(bri);
  FastLED.show();
}
