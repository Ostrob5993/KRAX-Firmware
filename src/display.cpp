#include "display.h"
#include "pins.h"
#include <cstdio>
#include <cstring>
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

void Display::drawInputTest(const InputTestState &s) {
    char line[64];

    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TL_DATUM);

    // Titre
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("TEST DES COMMANDES", 8, 4, 2);

    // Molette : position signee
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(line, sizeof(line), "Molette (menu) pos: %+ld", (long)s.encPos);
    tft.drawString(line, 8, 28, 2);

    // Compteurs par direction
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    snprintf(line, sizeof(line), "  horaire (>>): %lu", (unsigned long)s.encCw);
    tft.drawString(line, 8, 48, 2);
    snprintf(line, sizeof(line), "  anti    (<<): %lu", (unsigned long)s.encCcw);
    tft.drawString(line, 8, 66, 2);

    // Dernier sens observe
    const char *dirTxt = (s.encDir > 0) ? "horaire >>" :
                         (s.encDir < 0) ? "anti-horaire <<" : "aucun";
    tft.setTextColor(TFT_ORANGE, TFT_BLACK);
    snprintf(line, sizeof(line), "Dernier sens: %s", dirTxt);
    tft.drawString(line, 8, 86, 2);

    // Clic central de la molette : valider (OK)
    tft.setTextColor(s.clickDown ? TFT_GREEN : TFT_LIGHTGREY, TFT_BLACK);
    snprintf(line, sizeof(line), "Clic central (OK) : %s (%lu)",
             s.clickDown ? "APPUYE " : "relache", (unsigned long)s.clickCount);
    tft.drawString(line, 8, 108, 2);

    // Bouton du haut : retour
    tft.setTextColor(s.userDown ? TFT_GREEN : TFT_LIGHTGREY, TFT_BLACK);
    snprintf(line, sizeof(line), "Bouton haut (Retour): %s (%lu)",
             s.userDown ? "APPUYE " : "relache", (unsigned long)s.userCount);
    tft.drawString(line, 8, 128, 2);

    // Pied de page
    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    tft.drawString("Appui long bouton haut 2s = extinction", 8, 152, 1);
}
