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

void Display::drawFooter(const char *hint) {
    tft.fillRect(0, 148, 320, 22, TFT_DARKGREY);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
    tft.drawString(hint, 6, 155, 1);
}

// ---------------------------------------------------------------------------
// Ecran de test des commandes
// ---------------------------------------------------------------------------
void Display::drawInputTest(const InputTestState &s) {
    char line[64];

    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TL_DATUM);

    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("TEST DES COMMANDES", 8, 4, 2);

    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(line, sizeof(line), "Molette (menu) pos: %+ld", (long)s.encPos);
    tft.drawString(line, 8, 28, 2);

    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    snprintf(line, sizeof(line), "  horaire (>>): %lu", (unsigned long)s.encCw);
    tft.drawString(line, 8, 48, 2);
    snprintf(line, sizeof(line), "  anti    (<<): %lu", (unsigned long)s.encCcw);
    tft.drawString(line, 8, 66, 2);

    const char *dirTxt = (s.encDir > 0) ? "horaire >>" :
                         (s.encDir < 0) ? "anti-horaire <<" : "aucun";
    tft.setTextColor(TFT_ORANGE, TFT_BLACK);
    snprintf(line, sizeof(line), "Dernier sens: %s", dirTxt);
    tft.drawString(line, 8, 86, 2);

    tft.setTextColor(s.clickDown ? TFT_GREEN : TFT_LIGHTGREY, TFT_BLACK);
    snprintf(line, sizeof(line), "Clic central (OK) : %s (%lu)",
             s.clickDown ? "APPUYE " : "relache", (unsigned long)s.clickCount);
    tft.drawString(line, 8, 108, 2);

    tft.setTextColor(s.userDown ? TFT_GREEN : TFT_LIGHTGREY, TFT_BLACK);
    snprintf(line, sizeof(line), "Bouton haut (Retour): %s (%lu)",
             s.userDown ? "APPUYE " : "relache", (unsigned long)s.userCount);
    tft.drawString(line, 8, 128, 2);

    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    tft.drawString("Appui long bouton haut 2s = extinction", 8, 152, 1);
}

// ---------------------------------------------------------------------------
// Menu principal
// ---------------------------------------------------------------------------
void Display::drawMainMenu(int cursor, const char *const *items, int count) {
    tft.fillScreen(TFT_BLACK);

    // Bandeau de titre
    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("KRAX", 8, 4, 2);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(TFT_CYAN, TFT_NAVY);
    tft.drawString("Firmware beta", 312, 8, 1);
    tft.setTextDatum(TL_DATUM);

    // Liste des applications
    for (int i = 0; i < count && i < 5; i++) {
        const int y = 40 + i * 24;
        const bool sel = (i == cursor);
        if (sel) {
            tft.fillRect(6, y - 3, 308, 22, TFT_BLUE);
        }
        tft.setTextColor(sel ? TFT_WHITE : TFT_LIGHTGREY, sel ? TFT_BLUE : TFT_BLACK);
        char line[40];
        snprintf(line, sizeof(line), "%s %s", sel ? ">" : " ", items[i]);
        tft.drawString(line, 14, y, 2);
    }

    drawFooter("Molette=choisir  OK=ouvrir  Haut=retour  2s=off");
}

// ---------------------------------------------------------------------------
// Application WiFi
// ---------------------------------------------------------------------------
void Display::drawWifiScanning(uint32_t elapsedS, uint8_t dots) {
    tft.fillScreen(TFT_BLACK);

    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("WiFi", 8, 4, 2);

    char line[48];
    char dotBuf[5] = "";
    for (uint8_t i = 0; i < dots && i < 4; i++) {
        strcat(dotBuf, ".");
    }
    snprintf(line, sizeof(line), "Scan Wi-Fi%s", dotBuf);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(line, 160, 72, 2);

    snprintf(line, sizeof(line), "%lu s", (unsigned long)elapsedS);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(line, 160, 100, 2);
    tft.setTextDatum(TL_DATUM);

    drawFooter("Haut=retour");
}

void Display::drawWifiList(const WifiNetworkView *nets, int count, int sel, int topIndex) {
    tft.fillScreen(TFT_BLACK);

    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("WiFi", 8, 4, 2);

    char line[32];
    snprintf(line, sizeof(line), "%d/%d", sel + 1, count);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(TFT_CYAN, TFT_NAVY);
    tft.drawString(line, 312, 4, 2);
    tft.setTextDatum(TL_DATUM);

    for (int row = 0; row < WIFI_ROWS; row++) {
        const int idx = topIndex + row;
        if (idx >= count) {
            break;
        }
        const int y = 29 + row * 18;
        const bool selected = (idx == sel);
        const uint16_t bg = selected ? TFT_BLUE : TFT_BLACK;
        if (selected) {
            tft.fillRect(2, y - 1, 316, 17, TFT_BLUE);
        }

        tft.setTextColor(selected ? TFT_YELLOW : TFT_DARKGREY, bg);
        tft.drawString(selected ? ">" : " ", 5, y, 2);

        tft.setTextColor(selected ? TFT_WHITE : TFT_LIGHTGREY, bg);
        tft.drawString(nets[idx].ssid, 20, y, 2);

        uint16_t rssiColor = TFT_ORANGE;
        if (nets[idx].rssi >= -60) {
            rssiColor = TFT_GREEN;
        } else if (nets[idx].rssi >= -75) {
            rssiColor = TFT_YELLOW;
        }
        snprintf(line, sizeof(line), "%ld", (long)nets[idx].rssi);
        tft.setTextDatum(TR_DATUM);
        tft.setTextColor(selected ? TFT_WHITE : rssiColor, bg);
        tft.drawString(line, 314, y, 2);
        tft.setTextDatum(TL_DATUM);
    }

    drawFooter("Molette=defiler  OK=rescan  Haut=retour");
}

void Display::drawWifiMessage(const char *msg) {
    tft.fillScreen(TFT_BLACK);

    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("WiFi", 8, 4, 2);

    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(msg, 160, 84, 2);
    tft.setTextDatum(TL_DATUM);

    drawFooter("OK=rescan  Haut=retour");
}
