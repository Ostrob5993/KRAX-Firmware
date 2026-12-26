#include "display.h"
#include "pins.h"

bool Display::begin() {
    // Retroechairage eteint pendant l'init et le nettoyage : masque les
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

void Display::showTestPassed() {
    tft.fillScreen(TFT_BLACK);
    drawCentered("Test reussi", TFT_WHITE, 4);
}

void Display::showWaiting(const char *msg) {
    tft.fillScreen(TFT_BLACK);
    drawCentered(msg, TFT_WHITE, 2);
}

void Display::backlight(bool on) {
    digitalWrite(BOARD_TFT_BL, on ? HIGH : LOW);
}

void Display::drawCentered(const char *msg, uint32_t color, uint8_t font) {
    tft.setTextColor(color);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(msg, tft.width() / 2, tft.height() / 2, font);
}
