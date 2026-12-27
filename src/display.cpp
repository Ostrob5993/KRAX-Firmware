#include "display.h"
#include "pins.h"
#include "theme.h"
#include "fonts/inter_14.h"
#include "fonts/inter_18.h"
#include "fonts/inter_32.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <driver/gpio.h>
#include <esp32-hal-psram.h>

static inline uint32_t readU32Pgm(const uint8_t *p, uint32_t off) {
    return ((uint32_t)pgm_read_byte(p + off) << 24) |
           ((uint32_t)pgm_read_byte(p + off + 1) << 16) |
           ((uint32_t)pgm_read_byte(p + off + 2) << 8) |
           ((uint32_t)pgm_read_byte(p + off + 3));
}

bool Display::begin() {
    // Backlight off during init and clearing.
    pinMode(BOARD_TFT_BL, OUTPUT);
    digitalWrite(BOARD_TFT_BL, LOW);

    // Screen configuration comes from
    // reference/lib/TFT_eSPI/User_Setups/Setup214_LilyGo_T_Embed_PN532.h
    tft.begin();
    tft.setRotation(3);
    tft.fillScreen(TFT_BLACK);

    // PSRAM scratch buffer for smooth menu animation (108.8 KB).
    _animBuf = (uint16_t *)ps_malloc(320 * 170 * sizeof(uint16_t));
    if (!_animBuf) {
        _animBuf = (uint16_t *)malloc(320 * 170 * sizeof(uint16_t));
    }
    initMenuFont();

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
    _menuActive = false;
    _menuAnimating = false;
}

void Display::backlight(bool on) {
    digitalWrite(BOARD_TFT_BL, on ? HIGH : LOW);
}

void Display::showMessage(const char *msg) {
    tft.fillScreen(TFT_BLACK);
    _headerVisible = false;
    _menuActive = false;
    _menuAnimating = false;
    tft.loadFont(font_inter_32);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ABYSS_TEXT, TFT_BLACK);
    // -4 px: optical centering of the ink (ignores font descender room).
    tft.drawString(msg, tft.width() / 2, tft.height() / 2 - 4);
    tft.unloadFont();
    tft.setTextDatum(TL_DATUM);
}

// ---------------------------------------------------------------------------
// Top-right status: SD / USB labels, 4 battery bars.
// Requires the 14 px font to be loaded. Background is ABYSS_HEADER.
// ---------------------------------------------------------------------------
void Display::drawStatusIcons() {
    const uint16_t bg = ABYSS_HEADER;
    const uint16_t on = ABYSS_TEXT;
    const uint16_t off = ABYSS_BAR_OFF;

    // SD / USB labels: shown only when detected (USB = PC host, not a charger).
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(on, bg);
    int x = 282;
    if (_status.usb) {
        tft.drawString("USB", x, 12);
        x -= tft.textWidth("USB") + 8;
    }
    if (_status.sd) {
        tft.drawString("SD", x, 12);
    }

    // Battery: 4 bars = 25 / 50 / 75 / 100 % (rounded to nearest quarter).
    int bars = 0;
    if (_status.battery >= 0) {
        const int pct = _status.battery > 100 ? 100 : _status.battery;
        bars = (pct + 12) / 25;
        if (bars > 4) bars = 4;
    }
    const uint16_t fillCol = _status.charging ? ABYSS_CHARGE : on;
    for (int i = 0; i < 4; i++) {
        tft.fillRect(290 + i * 6, 7, 4, 10, i < bars ? fillCol : off);
    }
}

void Display::setStatus(const DeviceStatus &status) {
    if (_status.sd == status.sd && _status.usb == status.usb &&
        _status.charging == status.charging && _status.battery == status.battery) {
        return;
    }
    _status = status;
    if (!_headerVisible) return;

    // Refresh only the right part of the header bar (accent line kept).
    tft.fillRect(150, 0, 170, 22, ABYSS_HEADER);
    tft.loadFont(font_inter_14);
    drawStatusIcons();
    tft.unloadFont();
}

// ---------------------------------------------------------------------------
// Menu screen (main menu in 2 columns, Settings in 1 column)
// ---------------------------------------------------------------------------
void Display::drawMenu(const char *title, int cursor, const char *const *items,
                       int count, int columns, const char *hint) {
    tft.fillScreen(TFT_BLACK);
    _menuActive = false;
    _menuAnimating = false;

    // Header bar and title (18 px font).
    tft.fillRect(0, 0, 320, 24, ABYSS_HEADER);
    tft.fillRect(0, 22, 320, 2, ABYSS_ACCENT);
    tft.loadFont(font_inter_18);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ABYSS_TEXT, ABYSS_HEADER);
    tft.drawString(title, 8, 12);

    const int cols = (columns >= 2) ? 2 : 1;
    const int rowsPerCol = (cols == 2) ? ((count + 1) / 2) : count;
    const int maxItems = cols * 5;
    for (int i = 0; i < count && i < maxItems; i++) {
        const int col = (cols == 2) ? (i / rowsPerCol) : 0;
        const int row = (cols == 2) ? (i % rowsPerCol) : i;
        const int y = 40 + row * 24;
        const int x = (cols == 2) ? (6 + col * 156) : 6;
        const int w = (cols == 2) ? 152 : 308;
        const bool sel = (i == cursor);
        if (sel) {
            tft.fillRect(x, y - 11, w, _boxH, ABYSS_ACCENT);
        }
        tft.setTextColor(sel ? ABYSS_TEXT : ABYSS_TEXT_DIM, sel ? ABYSS_ACCENT : TFT_BLACK);
        tft.drawString(sel ? ">" : " ", x + 10, y);
        tft.drawString(items[i], x + 27, y);
    }

    // Small text: status icons and footer hint (14 px font).
    tft.loadFont(font_inter_14);
    drawStatusIcons();

    tft.fillRect(0, 148, 320, 22, ABYSS_HINT_BAR);
    tft.fillRect(0, 148, 320, 2, ABYSS_ACCENT);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ABYSS_TEXT, ABYSS_HINT_BAR);
    tft.drawString(hint, 8, 158);
    tft.unloadFont();

    tft.setTextDatum(TL_DATUM);
    _headerVisible = true;

    // Remember menu state for the smooth selection animation.
    _menuItems = items;
    _menuTitle = title;
    _menuHint = hint;
    _menuCount = count;
    _menuColumns = cols;
    _menuCursor = cursor;
    cellBox(cursor, _boxX, _boxY, _boxW);
    _menuActive = true;
}

// ---------------------------------------------------------------------------
// Smooth menu selection animation
// ---------------------------------------------------------------------------
void Display::initMenuFont() {
    if (_fontReady) return;
    const uint8_t *f = font_inter_18;
    const uint32_t gCount = readU32Pgm(f, 0);
    const uint32_t ascent = readU32Pgm(f, 16);
    const uint32_t descent = readU32Pgm(f, 20);

    memset(_glyphs, 0, sizeof(_glyphs));
    uint32_t bitmapPtr = 24 + gCount * 28;
    uint32_t maxDescent = descent;
    for (uint32_t i = 0; i < gCount; i++) {
        const uint32_t o = 24 + i * 28;
        const uint32_t code = readU32Pgm(f, o);
        const uint32_t h = readU32Pgm(f, o + 4);
        const uint32_t w = readU32Pgm(f, o + 8);
        const uint32_t adv = readU32Pgm(f, o + 12);
        const int16_t dy = (int16_t)(readU32Pgm(f, o + 16) & 0xFFFF);
        const int8_t dx = (int8_t)(readU32Pgm(f, o + 20) & 0xFF);
        if (code >= 32 && code < 128) {
            GlyphInfo &g = _glyphs[code - 32];
            g.w = (uint8_t)w;
            g.h = (uint8_t)h;
            g.adv = (uint8_t)adv;
            g.dx = dx;
            g.dy = dy;
            g.off = bitmapPtr;
        }
        if (((code > 0x20 && code < 0xA0 && code != 0x7F) || code > 0xFF) &&
            ((int16_t)h - dy) > (int)maxDescent) {
            maxDescent = (uint16_t)((int16_t)h - dy);
        }
        bitmapPtr += w * h;
    }
    _fontAscent = (uint8_t)ascent;
    _fontDescent = (uint8_t)descent;
    _fontMaxDescent = (uint8_t)maxDescent;
    _fontYAdvance = (uint8_t)(ascent + maxDescent);
    _fontSpaceWidth = (uint8_t)((ascent + descent) * 2 / 7);
    _fontReady = true;
}

void Display::cellBox(int cursor, int &x, int &y, int &w) const {
    const int cols = (_menuColumns >= 2) ? 2 : 1;
    int rows = (cols == 2) ? ((_menuCount + 1) / 2) : _menuCount;
    if (rows < 1) rows = 1;
    const int col = (cols == 2) ? (cursor / rows) : 0;
    const int row = (cols == 2) ? (cursor % rows) : cursor;
    x = (cols == 2) ? (6 + col * 156) : 6;
    w = (cols == 2) ? 152 : 308;
    y = 40 + row * 24 - 11;
}

void Display::drawTextClipped(const char *s, int x, int cursorY,
                              int clipX, int clipY, int clipW, int clipH,
                              int boxX, int boxY, int boxW, int boxH) {
    if (!_animBuf || !_fontReady || !s) return;
    int cursorX = x;
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
        const uint8_t code = *p;
        if (code == 0x20) {
            cursorX += _fontSpaceWidth;
            continue;
        }
        if (code < 32 || code >= 128) continue;
        const GlyphInfo &g = _glyphs[code - 32];
        if (g.w == 0 || g.h == 0) {
            cursorX += g.adv;
            continue;
        }
        const int cx = cursorX + g.dx;
        const int cy = cursorY + _fontAscent - g.dy;
        const uint8_t *bmp = font_inter_18 + g.off;
        for (int yy = 0; yy < g.h; yy++) {
            const int py = cy + yy;
            if (py < clipY || py >= clipY + clipH) continue;
            const bool rowInBox = (py >= boxY && py < boxY + boxH);
            const uint8_t *rowb = bmp + yy * g.w;
            for (int xx = 0; xx < g.w; xx++) {
                const int px = cx + xx;
                if (px < clipX || px >= clipX + clipW) continue;
                const uint8_t a = pgm_read_byte(rowb + xx);
                if (!a) continue;
                const bool inBox = rowInBox && px >= boxX && px < boxX + boxW;
                const uint16_t bg = inBox ? ABYSS_ACCENT : TFT_BLACK;
                const uint16_t fg = inBox ? ABYSS_TEXT : ABYSS_TEXT_DIM;
                const uint16_t col = (a == 255) ? fg : tft.alphaBlend(a, fg, bg);
                _animBuf[(py - clipY) * clipW + (px - clipX)] = col;
            }
        }
        cursorX += g.adv;
    }
}

void Display::composeMenuRect(int x0, int y0, int w, int h,
                              int boxX, int boxY, bool drawArrow) {
    if (!_animBuf || !_menuItems || !_fontReady) return;

    // Background: blue inside the moving highlight box, black elsewhere.
    for (int yy = 0; yy < h; yy++) {
        const int sy = y0 + yy;
        uint16_t *dst = _animBuf + yy * w;
        const bool rowInBox = (sy >= boxY && sy < boxY + _boxH);
        if (rowInBox) {
            int a = boxX - x0;
            int b = a + _boxW;
            if (a < 0) a = 0;
            if (b > w) b = w;
            for (int xx = 0; xx < w; xx++) {
                dst[xx] = (xx >= a && xx < b) ? ABYSS_ACCENT : TFT_BLACK;
            }
        } else {
            for (int xx = 0; xx < w; xx++) dst[xx] = TFT_BLACK;
        }
    }

    const int cols = (_menuColumns >= 2) ? 2 : 1;
    const int maxItems = cols * 5;
    for (int i = 0; i < _menuCount && i < maxItems; i++) {
        int bx, by, bw;
        cellBox(i, bx, by, bw);
        if (bx + bw <= x0 || bx >= x0 + w || by + _boxH <= y0 || by >= y0 + h) {
            continue;
        }
        const int cursorY = (by + 11) - _fontYAdvance / 2;
        if (drawArrow && i == _menuCursor) {
            drawTextClipped(">", bx + 10, cursorY, x0, y0, w, h,
                            boxX, boxY, _boxW, _boxH);
        }
        drawTextClipped(_menuItems[i], bx + 27, cursorY, x0, y0, w, h,
                        boxX, boxY, _boxW, _boxH);
    }
}

void Display::setMenuCursor(int cursor) {
    if (!_menuActive || !_menuItems || cursor == _menuCursor) return;
    initMenuFont();
    _menuCursor = cursor;

    int tx, ty, tw;
    cellBox(cursor, tx, ty, tw);
    if (!_animBuf || !_fontReady) {
        drawMenu(_menuTitle, cursor, _menuItems, _menuCount, _menuColumns, _menuHint);
        return;
    }
    const int dx = abs(tx - _boxX);
    const int dy = abs(ty - _boxY);
    const int dist = dx > dy ? dx : dy;

    if (dist == 0) {
        _menuAnimating = false;
        _boxX = tx;
        _boxY = ty;
        _boxW = tw;
        composeMenuRect(tx, ty, tw, _boxH, tx, ty, true);
        tft.pushImage(tx, ty, tw, _boxH, _animBuf);
        return;
    }

    _animFromX = _boxX;
    _animFromY = _boxY;
    _animToX = tx;
    _animToY = ty;
    _boxW = tw;
    _animDurationMs = 70 + (dist * 6) / 10;
    if (_animDurationMs > 160) _animDurationMs = 160;
    _animStartMs = millis();
    _animNextFrameUs = micros();
    _menuAnimating = true;
}

void Display::updateMenuAnimation() {
    if (!_menuActive || !_menuAnimating || !_animBuf) return;

    const uint32_t nowUs = micros();
    if ((int32_t)(nowUs - _animNextFrameUs) < 0) return;
    _animNextFrameUs += 13333; // 75 Hz target (13.333 ms)
    if ((int32_t)(nowUs - _animNextFrameUs) > 40000) {
        _animNextFrameUs = nowUs + 13333;
    }

    uint32_t elapsed = millis() - _animStartMs;
    float u = (float)elapsed / (float)_animDurationMs;
    if (u > 1.0f) u = 1.0f;
    // Smoothstep easing: fluid acceleration and deceleration.
    const float e = u * u * (3.0f - 2.0f * u);
    int nx = _animFromX + (int)lroundf((float)(_animToX - _animFromX) * e);
    int ny = _animFromY + (int)lroundf((float)(_animToY - _animFromY) * e);
    const bool done = (u >= 1.0f);
    if (done) {
        nx = _animToX;
        ny = _animToY;
    }

    if (nx != _boxX || ny != _boxY || done) {
        int x0 = (_boxX < nx) ? _boxX : nx;
        int y0 = (_boxY < ny) ? _boxY : ny;
        int x1 = ((_boxX + _boxW) > (nx + _boxW)) ? (_boxX + _boxW) : (nx + _boxW);
        int y1 = ((_boxY + _boxH) > (ny + _boxH)) ? (_boxY + _boxH) : (ny + _boxH);
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > 320) x1 = 320;
        if (y1 > 170) y1 = 170;
        const int w = x1 - x0;
        const int h = y1 - y0;
        _boxX = nx;
        _boxY = ny;
        if (w > 0 && h > 0) {
            composeMenuRect(x0, y0, w, h, nx, ny, done);
            tft.pushImage(x0, y0, w, h, _animBuf);
        }
    }
    if (done) _menuAnimating = false;
}

// ---------------------------------------------------------------------------
// App screen
// ---------------------------------------------------------------------------
void Display::drawApp(const char *title, const char *line1, const char *line2,
                      const char *line3, const char *hint) {
    tft.fillScreen(TFT_BLACK);
    _menuActive = false;
    _menuAnimating = false;

    // Header bar and title (18 px font).
    tft.fillRect(0, 0, 320, 24, ABYSS_HEADER);
    tft.fillRect(0, 22, 320, 2, ABYSS_ACCENT);
    tft.loadFont(font_inter_18);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ABYSS_TEXT, ABYSS_HEADER);
    tft.drawString(title, 8, 12);

    const char *lines[3] = {line1, line2, line3};
    for (int i = 0; i < 3; i++) {
        if (!lines[i]) continue;
        tft.setTextColor(i == 0 ? ABYSS_TEXT : ABYSS_TEXT_DIM, TFT_BLACK);
        tft.drawString(lines[i], 14, 54 + i * 28);
    }

    // Small text: status icons and footer hint (14 px font).
    tft.loadFont(font_inter_14);
    drawStatusIcons();

    tft.fillRect(0, 148, 320, 22, ABYSS_HINT_BAR);
    tft.fillRect(0, 148, 320, 2, ABYSS_ACCENT);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ABYSS_TEXT, ABYSS_HINT_BAR);
    tft.drawString(hint, 8, 158);
    tft.unloadFont();

    tft.setTextDatum(TL_DATUM);
    _headerVisible = true;
}
