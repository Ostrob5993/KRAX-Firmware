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
    // Shows a centered message on black (theme text colour).
    void showMessage(const char *msg);
    // Shows the skull logo (made of "1" and "0") with a small caption.
    void showLogo(const char *caption);

    // Menu screen: 1 column or 2 columns (2 columns = 5 rows x 2, 10 items max).
    void drawMenu(const char *title, int cursor, const char *const *items,
                  int count, int columns, const char *hint);
    // Animates the blue selection box to a new cursor (target ~75 Hz).
    void setMenuCursor(int cursor);
    // Call from loop(): renders animation frames (non-blocking).
    void updateMenuAnimation();
    bool menuAnimating() const { return _menuAnimating; }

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

    // --- Smooth menu animation state (Inter 18 px VLW glyph cache) ---
    struct GlyphInfo {
        uint8_t w, h, adv;
        int8_t dx;
        int16_t dy;
        uint32_t off;
    };
    GlyphInfo _glyphs[96];
    uint8_t _fontAscent = 0;
    uint8_t _fontDescent = 0;
    uint8_t _fontMaxDescent = 0;
    uint8_t _fontYAdvance = 0;
    uint8_t _fontSpaceWidth = 0;
    bool _fontReady = false;

    const char *const *_menuItems = nullptr;
    const char *_menuTitle = nullptr;
    const char *_menuHint = nullptr;
    int _menuCount = 0;
    int _menuColumns = 1;
    int _menuCursor = 0;
    bool _menuActive = false;
    bool _menuAnimating = false;

    uint16_t *_animBuf = nullptr;   // PSRAM scratch for dirty rects (320x170 max)
    uint16_t *_bgBuf = nullptr;     // PSRAM menu background (skull watermark)

    // --- Menu background: matrix rain + skull watermark (digits "1" and "0") ---
    void renderBackground();     // builds _bgBuf once (PSRAM)
    void pushBackground();       // pushes _bgBuf to the screen
    int _boxX = 0, _boxY = 0, _boxW = 0;
    static const int _boxH = 22;
    int _animFromX = 0, _animFromY = 0, _animToX = 0, _animToY = 0;
    int _animDurationMs = 1;
    uint32_t _animStartMs = 0;
    uint32_t _animNextFrameUs = 0;

    void initMenuFont();
    void cellBox(int cursor, int &x, int &y, int &w) const;
    void composeMenuRect(int x0, int y0, int w, int h,
                         int boxX, int boxY, bool drawArrow);
    void drawTextClipped(const char *s, int x, int cursorY,
                         int clipX, int clipY, int clipW, int clipH,
                         int boxX, int boxY, int boxW, int boxH);
};
