#include "display.h"
#include "pins.h"
#include "theme.h"
#include "fonts/pixel_16.h"
#include "logo/dragon.h"
#include <cmath>
#include <cstring>
#include <driver/gpio.h>
#include <esp32-hal-psram.h>

namespace {

constexpr int W = 320;
constexpr int H = 170;
constexpr int HEADER_MID = 12;       // vertical centre of the header text
constexpr int HINT_Y = 148;         // footer bar: y 148..170
constexpr int HINT_MID = 159;       // vertical centre of the footer text
constexpr int ROW_Y0 = 40;          // centre of the first menu row
constexpr int ROW_PITCH = 24;
constexpr int CELL_X = 6;           // cells start x (column 0)
constexpr int CELL_W = 152;         // cell width in 2 columns (308 in 1 column)
constexpr int CELL_STEP = 156;      // column pitch in 2 columns
constexpr int ARROW_X = 10;         // ">" offset inside a cell
constexpr int ITEM_X = 27;          // item text offset inside a cell
constexpr int STATUS_X = 150;       // status zone starts here (refresh area)
constexpr int LABEL_RIGHT = 276;    // right edge of the SD / USB labels
constexpr int BAR_X = 284;         // first battery bar
constexpr int BAR_PITCH = 6, BAR_W = 4, BAR_Y = 7, BAR_H = 10;

// Lightning bolt (6x9), shown next to the battery bars while charging.
// One byte per row, bit 5 = left pixel.
const uint8_t kBolt[11] = {0x18, 0x30, 0x30, 0x60, 0x7C, 0x18, 0x30, 0x30, 0x60, 0x60, 0xC0};
constexpr int BOLT_W = 7, BOLT_H = 11;
constexpr int BOLT_X = 311, BOLT_Y = 6;

// Frame buffers (PSRAM): static menu frame, current frame, partial push.
uint16_t *bgBuf = nullptr;
uint16_t *fb = nullptr;
uint16_t *scratch = nullptr;

// Active clipping rectangle for the drawing primitives (default: screen).
int clipX0 = 0, clipY0 = 0, clipX1 = W, clipY1 = H;

// Limits the following drawing calls to a rectangle (restored on scope exit).
class ClipScope {
public:
    ClipScope(int x, int y, int w, int h) {
        _sx0 = clipX0; _sy0 = clipY0; _sx1 = clipX1; _sy1 = clipY1;
        clipX0 = x; clipY0 = y; clipX1 = x + w; clipY1 = y + h;
    }
    ~ClipScope() {
        clipX0 = _sx0; clipY0 = _sy0; clipX1 = _sx1; clipY1 = _sy1;
    }
private:
    int _sx0, _sy0, _sx1, _sy1;
};

// Fills a rectangle of "dst" (clipped to the screen and the clip scope).
void fillRect(uint16_t *dst, int x, int y, int w, int h, uint16_t color) {
    const int x0 = x > clipX0 ? x : clipX0;
    const int y0 = y > clipY0 ? y : clipY0;
    const int x1 = x + w < clipX1 ? x + w : clipX1;
    const int y1 = y + h < clipY1 ? y + h : clipY1;
    if (x1 <= x0 || y1 <= y0) return;
    for (int yy = y0; yy < y1; yy++) {
        uint16_t *row = dst + yy * W;
        for (int xx = x0; xx < x1; xx++) row[xx] = color;
    }
}

// Fills the whole buffer with one colour.
void fillAll(uint16_t *dst, uint16_t color) {
    for (int i = 0; i < W * H; i++) dst[i] = color;
}

// Width of a string drawn with the bitmap font ("scale" = pixel size).
int textWidth(const char *s, int scale = 1) {
    int w = 0;
    for (; *s; s++) {
        const unsigned char c = (unsigned char)*s;
        if (c == ' ') w += PIXEL_SPACE;
        else if (c >= PIXEL_FIRST && c < PIXEL_FIRST + PIXEL_COUNT)
            w += pixelGlyphs[c - PIXEL_FIRST].adv;
    }
    return w * scale;
}

// Writes the ink of a string whose baseline is at "baseline". Only the ink
// pixels are written (the background is left untouched). "box" (optional)
// keeps the ink inside that rectangle.
void drawText(uint16_t *dst, const char *s, int x, int baseline,
              uint16_t color, int scale = 1, const int *box = nullptr) {
    for (; *s; s++) {
        const unsigned char c = (unsigned char)*s;
        if (c == ' ') { x += PIXEL_SPACE * scale; continue; }
        if (c < PIXEL_FIRST || c >= PIXEL_FIRST + PIXEL_COUNT) continue;
        const PixelGlyph &g = pixelGlyphs[c - PIXEL_FIRST];
        const int rowBytes = (g.w + 7) >> 3;
        for (int gy = 0; gy < g.h; gy++) {
            const uint8_t *row = pixelBits + g.off + gy * rowBytes;
            const int py = baseline + (g.top + gy) * scale;
            int runX = -1;
            for (int gx = 0; gx <= g.w; gx++) {
                const bool on = gx < g.w && (row[gx >> 3] & (0x80 >> (gx & 7)));
                if (on && runX < 0) runX = gx;
                if (!on && runX >= 0) {
                    const int rx = x + g.dx + runX * scale;
                    const int rw = (gx - runX) * scale;
                    if (box) {
                        const int bx1 = box[0] + box[2], by1 = box[1] + box[3];
                        const int bx0 = rx > box[0] ? rx : box[0];
                        const int by0 = py > box[1] ? py : box[1];
                        const int bx2 = rx + rw < bx1 ? rx + rw : bx1;
                        const int by2 = py + scale < by1 ? py + scale : by1;
                        if (bx2 > bx0 && by2 > by0)
                            fillRect(dst, bx0, by0, bx2 - bx0, by2 - by0, color);
                    } else {
                        fillRect(dst, rx, py, rw, scale, color);
                    }
                    runX = -1;
                }
            }
        }
        x += g.adv * scale;
    }
}

// Draws a centred string (vertical centre "cy", font "scale").
void drawTextCentered(uint16_t *dst, const char *s, int cy, uint16_t color,
                      int scale = 1) {
    const int w = textWidth(s, scale);
    drawText(dst, s, (W - w) / 2, cy + (PIXEL_CAP * scale) / 2, color, scale);
}

// 1-bit bitmap (rows packed MSB first, padded to whole bytes).
void drawBitmap(uint16_t *dst, const uint8_t *bits, int bw, int bh,
                int x, int y, uint16_t color) {
    const int rowBytes = (bw + 7) >> 3;
    for (int yy = 0; yy < bh; yy++) {
        const uint8_t *row = bits + yy * rowBytes;
        int runX = -1;
        for (int xx = 0; xx <= bw; xx++) {
            const bool on = xx < bw && (row[xx >> 3] & (0x80 >> (xx & 7)));
            if (on && runX < 0) runX = xx;
            if (!on && runX >= 0) {
                fillRect(dst, x + runX, y + yy, xx - runX, 1, color);
                runX = -1;
            }
        }
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Basic screens
// ---------------------------------------------------------------------------
bool Display::begin() {
    // Backlight off during init and clearing.
    pinMode(BOARD_TFT_BL, OUTPUT);
    digitalWrite(BOARD_TFT_BL, LOW);

    // Screen configuration comes from
    // reference/lib/TFT_eSPI/User_Setups/Setup214_LilyGo_T_Embed_PN532.h
    tft.begin();
    tft.setRotation(3);
    tft.fillScreen(ROOT_BG);

    // Frame buffers (108.8 KB each, PSRAM).
    bgBuf = (uint16_t *)ps_malloc(W * H * sizeof(uint16_t));
    fb = (uint16_t *)ps_malloc(W * H * sizeof(uint16_t));
    scratch = (uint16_t *)ps_malloc(W * H * sizeof(uint16_t));

    // Panel safety margin, backlight still latched/off.
    delay(100);

    // Release the hold placed before deep sleep (pin latched LOW) and
    // turn the backlight on: the screen is already clean black.
    digitalWrite(BOARD_TFT_BL, HIGH);
    gpio_hold_dis(static_cast<gpio_num_t>(BOARD_TFT_BL));
    return bgBuf && fb && scratch;
}

void Display::clear() {
    _headerVisible = false;
    _menuActive = false;
    _menuAnimating = false;
    if (!fb) {
        tft.fillScreen(ROOT_BG);
        return;
    }
    fillAll(fb, ROOT_BG);
    tft.pushImage(0, 0, W, H, fb);
}

void Display::backlight(bool on) {
    digitalWrite(BOARD_TFT_BL, on ? HIGH : LOW);
}

void Display::pushRect(int x, int y, int w, int h) {
    if (!fb || !scratch || w <= 0 || h <= 0) return;
    if (w == W) {
        tft.pushImage(x, y, w, h, fb + y * W);
        return;
    }
    // TFT_eSPI needs contiguous pixels: copy the rows of the region.
    for (int yy = 0; yy < h; yy++) {
        memcpy(scratch + yy * w, fb + (y + yy) * W + x, w * sizeof(uint16_t));
    }
    tft.pushImage(x, y, w, h, scratch);
}

void Display::showMessage(const char *msg) {
    if (!fb) return;
    _headerVisible = false;
    _menuActive = false;
    _menuAnimating = false;
    fillAll(fb, ROOT_BG);
    drawTextCentered(fb, msg, H / 2, ROOT_FG);
    tft.pushImage(0, 0, W, H, fb);
}

void Display::showLogo(const char *caption) {
    if (!fb) return;
    _headerVisible = false;
    _menuActive = false;
    _menuAnimating = false;
    fillAll(fb, ROOT_BG);
    drawBitmap(fb, DRAGON_bits, DRAGON_W, DRAGON_H,
               (W - DRAGON_W) / 2, HINT_Y - DRAGON_H - 4, ROOT_FG);
    drawTextCentered(fb, caption, HINT_MID, ROOT_FG);
    tft.pushImage(0, 0, W, H, fb);
}

// ---------------------------------------------------------------------------
// Top-right status: SD / USB labels, 4 battery bars, bolt while charging.
// ---------------------------------------------------------------------------
void Display::drawStatusIcons() {
    uint16_t *targets[2] = {bgBuf, fb};
    for (int t = 0; t < 2; t++) {
        uint16_t *dst = targets[t];
        if (!dst) continue;
        fillRect(dst, STATUS_X, 0, W - STATUS_X, HEADER_MID * 2, ROOT_BG);
        int right = LABEL_RIGHT;
        const int base = HEADER_MID + PIXEL_CAP / 2;
        if (_status.usb) {
            drawText(dst, "USB", right - textWidth("USB"), base, ROOT_FG);
            right -= textWidth("USB") + 8;
        }
        if (_status.sd) {
            drawText(dst, "SD", right - textWidth("SD"), base, ROOT_FG);
        }

        // Battery: 4 bars = 25 / 50 / 75 / 100 % (rounded to nearest quarter).
        int bars = 0;
        if (_status.battery >= 0) {
            const int pct = _status.battery > 100 ? 100 : _status.battery;
            bars = (pct + 12) / 25;
            if (bars > 4) bars = 4;
        }
        for (int i = 0; i < 4; i++) {
            const int x = BAR_X + i * BAR_PITCH;
            if (i < bars) {
                fillRect(dst, x, BAR_Y, BAR_W, BAR_H, ROOT_FG);
            } else {
                fillRect(dst, x, BAR_Y, BAR_W, BAR_H, ROOT_FG);      // outline
                fillRect(dst, x + 1, BAR_Y + 1, BAR_W - 2, BAR_H - 2, ROOT_BG);
            }
        }
        if (_status.charging) {
            drawBitmap(dst, kBolt, BOLT_W, BOLT_H, BOLT_X, BOLT_Y, ROOT_FG);
        }
    }
}

void Display::setStatus(const DeviceStatus &status) {
    if (_status.sd == status.sd && _status.usb == status.usb &&
        _status.charging == status.charging && _status.battery == status.battery) {
        return;
    }
    _status = status;
    if (!_headerVisible || !fb) return;
    // Refresh only the status zone (same place in every screen with a header).
    drawStatusIcons();
    pushRect(STATUS_X, 0, W - STATUS_X, HEADER_MID * 2);
}

// ---------------------------------------------------------------------------
// Shared layout of the screens with a header
// ---------------------------------------------------------------------------
static void drawHeader(uint16_t *dst, const char *title) {
    drawText(dst, title, 8, HEADER_MID + PIXEL_CAP / 2, ROOT_FG);
}

static void drawFooter(uint16_t *dst, const char *hint) {
    fillRect(dst, 0, HINT_Y, W, H - HINT_Y, ROOT_FG);
    drawText(dst, hint, 8, HINT_MID + PIXEL_CAP / 2, ROOT_BG);
}

// ---------------------------------------------------------------------------
// Menu screen (1 or 2 columns)
// ---------------------------------------------------------------------------
void Display::cellBox(int cursor, int &x, int &y, int &w) const {
    const int cols = (_menuColumns >= 2) ? 2 : 1;
    int rows = (cols == 2) ? ((_menuCount + 1) / 2) : _menuCount;
    if (rows < 1) rows = 1;
    const int col = (cols == 2) ? (cursor / rows) : 0;
    const int row = (cols == 2) ? (cursor % rows) : cursor;
    x = CELL_X + col * CELL_STEP;
    w = (cols == 2) ? CELL_W : (W - 2 * CELL_X);
    y = ROW_Y0 + row * ROW_PITCH - _boxH / 2;
}

void Display::drawMenu(const char *title, int cursor, const char *const *items,
                       int count, int columns, const char *hint) {
    _menuActive = false;
    _menuAnimating = false;
    if (!bgBuf || !fb) return;

    // Static frame: header, items (all white), status and footer.
    fillAll(bgBuf, ROOT_BG);
    drawHeader(bgBuf, title);
    _menuCount = count;
    _menuColumns = (columns >= 2) ? 2 : 1;
    const int maxItems = _menuColumns * 5;
    for (int i = 0; i < count && i < maxItems; i++) {
        int x, y, w;
        cellBox(i, x, y, w);
        drawText(bgBuf, items[i], x + ITEM_X, y + _boxH / 2 + PIXEL_CAP / 2,
                 ROOT_FG);
    }
    _headerVisible = true;
    drawStatusIcons();
    drawFooter(bgBuf, hint);

    // Current frame = static frame + selection box (black text) + arrow.
    memcpy(fb, bgBuf, W * H * sizeof(uint16_t));
    _menuItems = items;
    _menuTitle = title;
    _menuHint = hint;
    _menuCursor = cursor;
    cellBox(cursor, _boxX, _boxY, _boxW);
    composeMenuRect(0, 0, W, H, true);
    tft.pushImage(0, 0, W, H, fb);

    _menuActive = true;
}

// ---------------------------------------------------------------------------
// Smooth menu selection animation
// ---------------------------------------------------------------------------
void Display::composeMenuRect(int x0, int y0, int w, int h, bool drawArrow) {
    // Static frame, with the selection box painted over it.
    const int boxX1 = _boxX + _boxW;
    for (int yy = y0; yy < y0 + h; yy++) {
        uint16_t *dst = fb + yy * W;
        const uint16_t *src = bgBuf + yy * W;
        const bool inRow = yy >= _boxY && yy < _boxY + _boxH;
        for (int xx = x0; xx < x0 + w; xx++) {
            dst[xx] = (inRow && xx >= _boxX && xx < boxX1) ? ROOT_FG : src[xx];
        }
    }
    // Text inside the box is drawn in black, over the white box.
    const int box[4] = {_boxX, _boxY, _boxW, _boxH};
    ClipScope scope(x0, y0, w, h);
    const int maxItems = _menuColumns * 5;
    for (int i = 0; i < _menuCount && i < maxItems; i++) {
        int bx, by, bw;
        cellBox(i, bx, by, bw);
        if (bx + bw <= x0 || bx >= x0 + w || by + _boxH <= y0 || by >= y0 + h) {
            continue;
        }
        const int base = by + _boxH / 2 + PIXEL_CAP / 2;
        if (drawArrow && i == _menuCursor) {
            drawText(fb, ">", bx + ARROW_X, base, ROOT_BG, 1, box);
        }
        drawText(fb, _menuItems[i], bx + ITEM_X, base, ROOT_BG, 1, box);
    }
}

void Display::setMenuCursor(int cursor) {
    if (!_menuActive || !_menuItems || cursor == _menuCursor) return;
    _menuCursor = cursor;

    int tx, ty, tw;
    cellBox(cursor, tx, ty, tw);
    if (!fb) {
        drawMenu(_menuTitle, cursor, _menuItems, _menuCount, _menuColumns,
                 _menuHint);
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
        composeMenuRect(tx, ty, tw, _boxH, true);
        pushRect(tx, ty, tw, _boxH);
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
    if (!_menuActive || !_menuAnimating || !fb) return;

    const uint32_t nowUs = micros();
    if ((int32_t)(nowUs - _animNextFrameUs) < 0) return;
    _animNextFrameUs += 13333;  // 75 Hz target (13.333 ms)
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
        if (x1 > W) x1 = W;
        if (y1 > H) y1 = H;
        const int w = x1 - x0;
        const int h = y1 - y0;
        _boxX = nx;
        _boxY = ny;
        if (w > 0 && h > 0) {
            composeMenuRect(x0, y0, w, h, done);
            pushRect(x0, y0, w, h);
        }
    }
    if (done) _menuAnimating = false;
}

// ---------------------------------------------------------------------------
// App screen
// ---------------------------------------------------------------------------
void Display::drawApp(const char *title, const char *line1, const char *line2,
                      const char *line3, const char *hint) {
    _menuActive = false;
    _menuAnimating = false;
    if (!bgBuf || !fb) return;
    fillAll(bgBuf, ROOT_BG);
    drawHeader(bgBuf, title);
    const char *lines[3] = {line1, line2, line3};
    for (int i = 0; i < 3; i++) {
        if (!lines[i]) continue;
        drawText(bgBuf, lines[i], 14, 48 + i * 28 + PIXEL_CAP / 2, ROOT_FG);
    }
    _headerVisible = true;
    drawStatusIcons();
    drawFooter(bgBuf, hint);
    memcpy(fb, bgBuf, W * H * sizeof(uint16_t));
    tft.pushImage(0, 0, W, H, fb);
}
