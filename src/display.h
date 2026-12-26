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

    // Menu screen: 1 column or 2 columns (2 columns = 5 rows x 2, 10 items max).
    void drawMenu(const char *title, int cursor, const char *const *items,
                  int count, int columns, const char *hint);
    // App screen: header title, up to 3 body lines, footer hint.
    void drawApp(const char *title, const char *line1, const char *line2,
                 const char *line3, const char *hint);

private:
    TFT_eSPI tft;
};
