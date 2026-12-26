#pragma once
#include <TFT_eSPI.h>

// Module d'affichage ST7789 (320x170) via TFT_eSPI.
class Display {
public:
    // Initialise l'ecran (retroeclairage eteint pendant l'init et le nettoyage).
    bool begin();
    // Efface l'ecran en noir (vide la GRAM avant extinction par exemple).
    void clear();
    // Allume / eteint le retroeclairage.
    void backlight(bool on);

private:
    TFT_eSPI tft;
};
