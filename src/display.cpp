#include "display.h"
#include "pins.h"

bool Display::begin() {
    // Retroeclairage eteint pendant l'init et le nettoyage : masque les
    // residus de GRAM (motif officiel du factory).
    pinMode(BOARD_TFT_BL, OUTPUT);
    digitalWrite(BOARD_TFT_BL, LOW);

    // La configuration de l'ecran vient de
    // reference/lib/TFT_eSPI/User_Setups/Setup214_LilyGo_T_Embed_PN532.h
    tft.begin();
    tft.setRotation(3);
    tft.fillScreen(TFT_BLACK);

    digitalWrite(BOARD_TFT_BL, HIGH);
    return true; // TFT_eSPI ne fournit pas de code d'erreur exploitable ici
}

void Display::clear() {
    tft.fillScreen(TFT_BLACK);
}

void Display::backlight(bool on) {
    digitalWrite(BOARD_TFT_BL, on ? HIGH : LOW);
}
