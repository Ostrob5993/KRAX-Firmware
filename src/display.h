#pragma once
#include <TFT_eSPI.h>

// Module d'affichage ST7789 (320x170) via TFT_eSPI.
class Display {
public:
    // Initialise l'ecran (retroeclairage eteint pendant l'init).
    bool begin();
    // Affiche un message blanc centre sur fond noir.
    void showMessage(const char *msg);
    // Allume / eteint le retroeclairage.
    void backlight(bool on);

private:
    TFT_eSPI tft;
    void drawCentered(const char *msg, uint32_t color, uint8_t font);
};
