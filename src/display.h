#pragma once
#include <TFT_eSPI.h>
#include <SPI.h>

// ST7789 display module (320x170) via TFT_eSPI, built-in font only.
class Display {
public:
    // Initializes the screen (backlight off during init).
    bool begin();
    // Fills the screen with black.
    void clear();
    // Turns the backlight on / off.
    void backlight(bool on);
    // Shows up to 5 lines on a black screen (built-in font, size 2).
    void showLines(const char *a, const char *b = nullptr, const char *c = nullptr,
                   const char *d = nullptr, const char *e = nullptr);

private:
    TFT_eSPI tft;
};
