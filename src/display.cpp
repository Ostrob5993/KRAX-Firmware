#include "display.h"
#include "pins.h"
#include <driver/gpio.h>

bool Display::begin() {
    // Retroeclairage eteint pendant l'init et le nettoyage.
    pinMode(BOARD_TFT_BL, OUTPUT);
    digitalWrite(BOARD_TFT_BL, LOW);

    // La configuration de l'ecran vient de
    // reference/lib/TFT_eSPI/User_Setups/Setup214_LilyGo_T_Embed_PN532.h
    tft.begin();
    tft.setRotation(3);
    tft.fillScreen(TFT_BLACK);

    // Marge de securite panneau, retroeclairage toujours fige/eteint.
    delay(100);

    // Libere le verrou pose avant le deep sleep (broche figee LOW) et
    // rallume le retroeclairage : l'ecran est deja noir propre.
    digitalWrite(BOARD_TFT_BL, HIGH);
    gpio_hold_dis(static_cast<gpio_num_t>(BOARD_TFT_BL));
    return true; // TFT_eSPI ne fournit pas de code d'erreur exploitable ici
}

void Display::clear() {
    tft.fillScreen(TFT_BLACK);
}

void Display::backlight(bool on) {
    digitalWrite(BOARD_TFT_BL, on ? HIGH : LOW);
}
