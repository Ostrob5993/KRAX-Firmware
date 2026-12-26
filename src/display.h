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

// Reseau Wi-Fi affiche dans la liste de l'application WiFi.
struct WifiNetworkView {
    char ssid[33];
    int32_t rssi;
};

static const int WIFI_ROWS = 6; // lignes visibles dans la liste WiFi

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

    // Menu principal : liste d'applications, curseur sur l'element choisi.
    void drawMainMenu(int cursor, const char *const *items, int count);

    // Application WiFi
    void drawWifiScanning(uint32_t elapsedS, uint8_t dots);
    void drawWifiList(const WifiNetworkView *nets, int count, int sel, int topIndex);
    void drawWifiMessage(const char *msg);

private:
    TFT_eSPI tft;
    void drawFooter(const char *hint);
};
