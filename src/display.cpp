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
    _headerVisible = false;
}

void Display::backlight(bool on) {
    digitalWrite(BOARD_TFT_BL, on ? HIGH : LOW);
}

void Display::showMessage(const char *msg) {
    tft.fillScreen(TFT_BLACK);
    _headerVisible = false;
    tft.loadFont(font_open_sans_32);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    // -5 px: optical centering of the ink (ignores font descender room).
    tft.drawString(msg, tft.width() / 2, tft.height() / 2 - 5);
    tft.unloadFont();
    tft.setTextDatum(TL_DATUM);
}

// ---------------------------------------------------------------------------
// Top-right status: SD / USB labels, battery icon + percent.
// Requires the 14 px font to be loaded. Background is TFT_NAVY.
// ---------------------------------------------------------------------------
void Display::drawStatusIcons() {
    const uint16_t bg = TFT_NAVY;
    const uint16_t on = TFT_WHITE;
    const uint16_t off = TFT_DARKGREY;

    // SD / USB labels: shown only when detected (USB = PC host, not a charger).
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(on, bg);
    int x = 242;
    if (_status.usb) {
        tft.drawString("USB", x, 12);
        x -= tft.textWidth("USB") + 8;
    }
    if (_status.sd) {
        tft.drawString("SD", x, 12);
    }

    // Battery icon (20x10 body + 2x4 terminal).
    const bool known = (_status.battery >= 0);
    const int pct = known ? (_status.battery > 100 ? 100 : _status.battery) : 0;
    const uint16_t battCol = known ? on : off;
    tft.drawRect(250, 7, 20, 10, battCol);
    tft.fillRect(270, 10, 2, 4, battCol);
    if (known) {
        const int fillW = (16 * pct + 50) / 100;
        if (fillW > 0) {
            tft.fillRect(252, 9, fillW, 6, _status.charging ? TFT_GREEN : TFT_WHITE);
        }
    }

    // Percent text, right aligned.
    char pctText[8];
    if (known) {
        snprintf(pctText, sizeof(pctText), "%d%%", pct);
    } else {
        snprintf(pctText, sizeof(pctText), "--%%");
    }
    tft.setTextColor(known ? on : TFT_LIGHTGREY, bg);
    tft.drawString(pctText, 312, 12);
}

void Display::setStatus(const DeviceStatus &status) {
    if (_status.sd == status.sd && _status.usb == status.usb &&
        _status.charging == status.charging && _status.battery == status.battery) {
        return;
    }
    _status = status;
    if (!_headerVisible) return;

    // Refresh only the right part of the header bar.
    tft.fillRect(150, 0, 170, 24, TFT_NAVY);
    tft.loadFont(font_open_sans_14);
    drawStatusIcons();
    tft.unloadFont();
}

// ---------------------------------------------------------------------------
// Menu screen (main menu in 2 columns, Settings in 1 column)
// ---------------------------------------------------------------------------
void Display::drawMenu(const char *title, int cursor, const char *const *items,
                       int count, int columns, const char *hint) {
    tft.fillScreen(TFT_BLACK);

    // Header bar and title (18 px font).
    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.loadFont(font_open_sans_18);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString(title, 8, 12);

    const int cols = (columns >= 2) ? 2 : 1;
    const int maxRows = 5;
    const int maxItems = cols * maxRows;
    for (int i = 0; i < count && i < maxItems; i++) {
        const int col = (cols == 2) ? (i / maxRows) : 0;
        const int row = (cols == 2) ? (i % maxRows) : i;
        const int y = 41 + row * 24;
        const int x = (cols == 2) ? (6 + col * 156) : 6;
        const int w = (cols == 2) ? 152 : 308;
        const bool sel = (i == cursor);
        if (sel) {
            tft.fillRect(x, y - 11, w, 22, TFT_BLUE);
        }
        tft.setTextColor(sel ? TFT_WHITE : TFT_LIGHTGREY, sel ? TFT_BLUE : TFT_BLACK);
        tft.drawString(sel ? ">" : " ", x + 10, y);
        tft.drawString(items[i], x + 30, y);
    }

    // Small text: status icons and footer hint (14 px font).
    tft.loadFont(font_open_sans_14);
    drawStatusIcons();

    tft.fillRect(0, 148, 320, 22, TFT_DARKGREY);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
    tft.drawString(hint, 8, 158);
    tft.unloadFont();

    tft.setTextDatum(TL_DATUM);
    _headerVisible = true;
}

// ---------------------------------------------------------------------------
// App screen
// ---------------------------------------------------------------------------
void Display::drawApp(const char *title, const char *line1, const char *line2,
                      const char *line3, const char *hint) {
    tft.fillScreen(TFT_BLACK);

    // Header bar and title (18 px font).
    tft.fillRect(0, 0, 320, 24, TFT_NAVY);
    tft.loadFont(font_open_sans_18);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString(title, 8, 12);

    const char *lines[3] = {line1, line2, line3};
    for (int i = 0; i < 3; i++) {
        if (!lines[i]) continue;
        tft.setTextColor(i == 0 ? TFT_WHITE : TFT_LIGHTGREY, TFT_BLACK);
        tft.drawString(lines[i], 14, 54 + i * 28);
    }

    // Small text: status icons and footer hint (14 px font).
    tft.loadFont(font_open_sans_14);
    drawStatusIcons();

    tft.fillRect(0, 148, 320, 22, TFT_DARKGREY);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
    tft.drawString(hint, 8, 158);
    tft.unloadFont();

    tft.setTextDatum(TL_DATUM);
    _headerVisible = true;
}
