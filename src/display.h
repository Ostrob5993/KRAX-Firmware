#pragma once
#include <TFT_eSPI.h>

// ST7789 display module (320x170) via TFT_eSPI.
class Display {
public:
    // Initializes the screen (backlight off during init).
    bool begin();
    // Fills the screen with black.
    void clear();
    // Turns the backlight on / off.
    void backlight(bool on);
    // Shows a centered white message on black.
    void showMessage(const char *msg);

    // Main menu: app list, cursor on the selected entry.
    void drawMainMenu(int cursor, const char *const *items, int count);

private:
    TFT_eSPI tft;
    void drawFooter(const char *hint);
    void drawHeader(const char *title);
};
