#pragma once
#include <TFT_eSPI.h>

// Module d'affichage ST7789 (320x170) via TFT_eSPI.
class Display {
public:
    // Initialise l'ecran. Retourne true si l'ecran repond.
    bool begin();
    // Affiche un ecran noir avec "Test reussi" en blanc, centre.
    void showTestPassed();
    // Affiche un message d'attente centre.
    void showWaiting(const char *msg);
    // Allume / eteint le retroeclairage.
    void backlight(bool on);

private:
    TFT_eSPI tft;
    void drawCentered(const char *msg, uint32_t color, uint8_t font);
};
