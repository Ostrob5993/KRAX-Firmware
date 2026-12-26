#pragma once
#include <FastLED.h>
#include "pins.h"

// Module LED : 8 x WS2813 sur GPIO 14 (motif officiel ws2812_test).
class Leds {
public:
    // Enregistre le ruban et force l'extinction propre de toutes les LED.
    void begin();
    // Place future pour les effets ; rien a faire pour l'instant.
    void update();
    // Redessine toutes les LED eteintes (apres remise sous tension).
    void off();

private:
    CRGB _leds[BOARD_WS2812_NUM];
};
