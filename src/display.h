#pragma once
#include <TFT_eSPI.h>

// WiFi network shown in the WiFi app list.
struct WifiNetworkView {
    char ssid[33];
    uint8_t bssid[6];
    int8_t channel;
    int32_t rssi;
};

static const int WIFI_ROWS = 6; // visible rows in the WiFi list

// ST7789 display module (320x170) via TFT_eSPI.
class Display {
public:
    // Initializes the screen (backlight off during init).
    bool begin();
    // Fills the screen with black.
    void clear();
    // Turns the backlight on / off.
    void backlight(bool on);

    // Main menu: app list, cursor on the selected entry.
    void drawMainMenu(int cursor, const char *const *items, int count);

    // WiFi app screens
    void drawWifiMenu(int cursor);
    void drawWifiScanning(uint32_t elapsedS, uint8_t dots);
    void drawWifiList(const WifiNetworkView *nets, int count, int sel, int topIndex);
    void drawWifiMessage(const char *msg);
    void drawWifiTargetMenu(const char *ssid, int cursor);
    void drawInfoScreen(const char *title, const char *l1, const char *l2,
                        const char *l3, const char *footer);

private:
    TFT_eSPI tft;
    void drawFooter(const char *hint);
    void drawHeader(const char *title);
};
