#pragma once
#include <FastLED.h>
#include "pins.h"

// LED module: 8 x WS2813 on GPIO 14 (official ws2812_test pattern).
class Leds {
public:
    // Registers the strip and cleanly turns all LEDs off.
    void begin();
    // Placeholder for future effects; nothing to do for now.
    void update();
    // Sets all LEDs to the same color and brightness.
    void setAll(CRGB color, uint8_t brightness);
    // Redraws all LEDs as off (after power restore).
    void off();

private:
    CRGB _leds[BOARD_WS2812_NUM];
};
