#pragma once
#include <TFT_eSPI.h>

// Etat des commandes a afficher sur l'ecran de test.
struct InputTestState {
    int32_t encPos;
    uint32_t encCw;
    uint32_t encCcw;
    int8_t encDir;       // +1 horaire, -1 anti-horaire, 0 aucun
    bool clickDown;      // clic central de la molette
    uint32_t clickCount;
    bool userDown;       // bouton utilisateur (pres de l'antenne 2,4G)
    uint32_t userCount;
};

// Module d'affichage ST7789 (320x170) via TFT_eSPI.
class Display {
public:
    // Initialise l'ecran (retroeclairage eteint pendant l'init).
    bool begin();
    // Efface l'ecran en noir.
    void clear();
    // Allume / eteint le retroeclairage.
    void backlight(bool on);
    // Ecran de test des commandes (rotation, clic, bouton utilisateur).
    void drawInputTest(const InputTestState &s);

private:
    TFT_eSPI tft;
};
