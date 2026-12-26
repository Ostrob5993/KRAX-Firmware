#include "leds.h"
#include "pins.h"

void Leds::begin() {
    FastLED.addLeds<WS2813, BOARD_WS2812_DATA, GBR>(_leds, BOARD_WS2812_NUM);
    FastLED.setBrightness(50);
    off();
}

void Leds::update() {
    // Nothing yet
}

void Leds::setAll(CRGB color, uint8_t brightness) {
    FastLED.setBrightness(brightness);
    fill_solid(_leds, BOARD_WS2812_NUM, color);
    FastLED.show();
}

void Leds::off() {
    fill_solid(_leds, BOARD_WS2812_NUM, CRGB::Black);
    FastLED.show();
}
