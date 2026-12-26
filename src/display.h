#pragma once
#include <TFT_eSPI.h>
#include <SPI.h>

// Compact status shown at the top right of every screen.
struct DeviceStatus {
    bool sd = false;          // micro SD mounted
    bool usb = false;         // USB connected to a PC (USB data host)
    bool charging = false;    // battery charging (pre-charge / fast charge)
    int battery = -1;         // percent 0..100, -1 = unknown
};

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

    // Updates the top-right status (redraws only if something changed).
    void setStatus(const DeviceStatus &status);
    // Shared SPI bus used by the display (for SD card, radios...).
    SPIClass &spi() { return tft.getSPIinstance(); }

private:
    TFT_eSPI tft;
    DeviceStatus _status;
    bool _headerVisible = false;
    void drawStatusIcons();
};
