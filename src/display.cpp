#include "display.h"
#include "pins.h"
#include "fonts/open_sans_14.h"
#include "fonts/open_sans_18.h"
#include "fonts/open_sans_32.h"
#include <cstdio>
#include <driver/gpio.h>

bool Display::begin() {
    // Backlight off during init and clearing.
    pinMode(BOARD_TFT_BL, OUTPUT);
    digitalWrite(BOARD_TFT_BL, LOW);

    // Screen configuration comes from
    // reference/lib/TFT_eSPI/User_Setups/Setup214_LilyGo_T_Embed_PN532.h
    tft.begin();
    tft.setRotation(3);
    tft.fillScreen(TFT_BLACK);

    // Panel safety margin, backlight still latched/off.
    delay(100);

    // Release the hold placed before deep sleep (pin latched LOW) and
    // turn the backlight on: the screen is already clean black.
    digitalWrite(BOARD_TFT_BL, HIGH);
    gpio_hold_dis(static_cast<gpio_num_t>(BOARD_TFT_BL));
    return true; // TFT_eSPI provides no usable error code here
}

void Display::clear() {
    tft.fillScreen(TFT_BLACK);
}

void Display::backlight(bool on) {
    digitalWrite(BOARD_TFT_BL, on ? HIGH : LOW);
}

void Display::showMessage(const char *msg) {
    tft.fillScreen(TFT_BLACK);
    tft.loadFont(font_open_sans_32);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    // -5 px: optical centering of the ink (ignores font descender room).
    tft.drawString(msg, tft.width() / 2, tft.height() / 2 - 5);
    tft.unloadFont();
    tft.setTextDatum(TL_DATUM);
}

// ---------------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------------
void Display::drawMainMenu(int cursor, const char *const *items, int count) {
    tft.fillScreen(TFT_BLACK);

    // Header bar and title (18 px font).
    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.loadFont(font_open_sans_18);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("KRAX", 8, 12);

    for (int i = 0; i < count && i < 5; i++) {
        const int y = 41 + i * 24;
        const bool sel = (i == cursor);
        if (sel) {
            tft.fillRect(6, y - 11, 308, 22, TFT_BLUE);
        }
        tft.setTextColor(sel ? TFT_WHITE : TFT_LIGHTGREY, sel ? TFT_BLUE : TFT_BLACK);
        tft.drawString(sel ? ">" : " ", 16, y);
        tft.drawString(items[i], 36, y);
    }

    // Small text: subtitle and footer hint (14 px font).
    tft.loadFont(font_open_sans_14);
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(TFT_CYAN, TFT_NAVY);
    tft.drawString("Firmware beta", 312, 12);

    tft.fillRect(0, 148, 320, 22, TFT_DARKGREY);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
    tft.drawString("Wheel=select  OK=open  Top=back  2s=off", 8, 158);
    tft.unloadFont();

    tft.setTextDatum(TL_DATUM);
}
