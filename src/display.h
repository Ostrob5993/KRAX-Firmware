#pragma once
#include <TFT_eSPI.h>

// Controls state shown on the input test screen.
struct InputTestState {
    int32_t encPos;
    uint32_t encCw;
    uint32_t encCcw;
    int8_t encDir;       // +1 clockwise, -1 counter-clockwise, 0 none
    bool clickDown;      // wheel center click
    uint32_t clickCount;
    bool userDown;       // user button (next to the 2.4G antenna)
    uint32_t userCount;
};

// WiFi network shown in the WiFi app list.
struct WifiNetworkView {
    char ssid[33];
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

    // Input test screen (wheel rotation, center click, user button).
    void drawInputTest(const InputTestState &s);

    // Main menu: app list, cursor on the selected entry.
    void drawMainMenu(int cursor, const char *const *items, int count);

    // WiFi app screens
    void drawWifiScanning(uint32_t elapsedS, uint8_t dots);
    void drawWifiList(const WifiNetworkView *nets, int count, int sel, int topIndex);
    void drawWifiMessage(const char *msg);

private:
    TFT_eSPI tft;
    void drawFooter(const char *hint);
};
