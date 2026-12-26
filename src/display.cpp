#include "display.h"
#include "pins.h"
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
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(msg, tft.width() / 2, tft.height() / 2, 4);
    tft.setTextDatum(TL_DATUM);
}

void Display::drawFooter(const char *hint) {
    tft.fillRect(0, 148, 320, 22, TFT_DARKGREY);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
    tft.drawString(hint, 6, 155, 1);
}

void Display::drawHeader(const char *title) {
    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString(title, 8, 4, 2);
}

// ---------------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------------
void Display::drawMainMenu(int cursor, const char *const *items, int count) {
    tft.fillScreen(TFT_BLACK);

    drawHeader("KRAX");
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(TFT_CYAN, TFT_NAVY);
    tft.drawString("Firmware beta", 312, 8, 1);
    tft.setTextDatum(TL_DATUM);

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

    drawFooter("Wheel=select  OK=open  Top=back  2s=off");
}
