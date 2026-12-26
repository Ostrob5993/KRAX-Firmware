#include "display.h"
#include "pins.h"
#include <cstdio>
#include <cstring>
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

// ---------------------------------------------------------------------------
// WiFi app: tools menu
// ---------------------------------------------------------------------------
void Display::drawWifiMenu(int cursor) {
    static const char *const items[] = {
        "Network scan", "Deauth all", "Auth flood", "Beacon spam", "Probe sniffer"
    };
    const int count = 5;

    tft.fillScreen(TFT_BLACK);
    drawHeader("WiFi");

    for (int i = 0; i < count; i++) {
        const int y = 32 + i * 23;
        const bool sel = (i == cursor);
        if (sel) {
            tft.fillRect(6, y - 3, 308, 22, TFT_BLUE);
        }
        tft.setTextColor(sel ? TFT_WHITE : TFT_LIGHTGREY, sel ? TFT_BLUE : TFT_BLACK);
        char line[40];
        snprintf(line, sizeof(line), "%s %s", sel ? ">" : " ", items[i]);
        tft.drawString(line, 14, y, 2);
    }

    drawFooter("Wheel=select  OK=open  Top=back");
}

// ---------------------------------------------------------------------------
// WiFi app: scan screens
// ---------------------------------------------------------------------------
void Display::drawWifiScanning(uint32_t elapsedS, uint8_t dots) {
    tft.fillScreen(TFT_BLACK);
    drawHeader("WiFi");

    char line[48];
    char dotBuf[5] = "";
    for (uint8_t i = 0; i < dots && i < 4; i++) {
        strcat(dotBuf, ".");
    }
    snprintf(line, sizeof(line), "Scanning WiFi%s", dotBuf);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(line, 160, 72, 2);

    snprintf(line, sizeof(line), "%lu s", (unsigned long)elapsedS);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(line, 160, 100, 2);
    tft.setTextDatum(TL_DATUM);

    drawFooter("Top=back");
}

void Display::drawWifiList(const WifiNetworkView *nets, int count, int sel, int topIndex) {
    tft.fillScreen(TFT_BLACK);
    drawHeader("WiFi");

    char line[32];
    snprintf(line, sizeof(line), "%d/%d", sel + 1, count);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(TFT_CYAN, TFT_NAVY);
    tft.drawString(line, 312, 4, 2);
    tft.setTextDatum(TL_DATUM);

    for (int row = 0; row < WIFI_ROWS; row++) {
        const int idx = topIndex + row;
        if (idx >= count) {
            break;
        }
        const int y = 29 + row * 18;
        const bool selected = (idx == sel);
        const uint16_t bg = selected ? TFT_BLUE : TFT_BLACK;
        if (selected) {
            tft.fillRect(2, y - 1, 316, 17, TFT_BLUE);
        }

        tft.setTextColor(selected ? TFT_YELLOW : TFT_DARKGREY, bg);
        tft.drawString(selected ? ">" : " ", 4, y, 2);

        tft.setTextColor(selected ? TFT_WHITE : TFT_LIGHTGREY, bg);
        tft.drawString(nets[idx].ssid, 16, y, 2);

        // Channel
        snprintf(line, sizeof(line), "ch%d", (int)nets[idx].channel);
        tft.setTextDatum(TR_DATUM);
        tft.setTextColor(selected ? TFT_CYAN : TFT_DARKGREY, bg);
        tft.drawString(line, 268, y, 2);

        // RSSI
        uint16_t rssiColor = TFT_ORANGE;
        if (nets[idx].rssi >= -60) {
            rssiColor = TFT_GREEN;
        } else if (nets[idx].rssi >= -75) {
            rssiColor = TFT_YELLOW;
        }
        snprintf(line, sizeof(line), "%ld", (long)nets[idx].rssi);
        tft.setTextColor(selected ? TFT_WHITE : rssiColor, bg);
        tft.drawString(line, 314, y, 2);
        tft.setTextDatum(TL_DATUM);
    }

    drawFooter("Wheel=select  OK=actions  Top=back");
}

void Display::drawWifiMessage(const char *msg) {
    tft.fillScreen(TFT_BLACK);
    drawHeader("WiFi");

    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(msg, 160, 84, 2);
    tft.setTextDatum(TL_DATUM);

    drawFooter("OK=rescan  Top=back");
}

// ---------------------------------------------------------------------------
// WiFi app: actions menu for the selected network
// ---------------------------------------------------------------------------
void Display::drawWifiTargetMenu(const char *ssid, int cursor) {
    static const char *const items[] = {"Deauth", "Capture WPA", "Crack WPA", "Rescan"};
    const int count = 4;

    tft.fillScreen(TFT_BLACK);
    drawHeader("WiFi");

    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(ssid, 8, 27, 2);

    for (int i = 0; i < count; i++) {
        const int y = 52 + i * 22;
        const bool sel = (i == cursor);
        if (sel) {
            tft.fillRect(6, y - 3, 308, 21, TFT_BLUE);
        }
        tft.setTextColor(sel ? TFT_WHITE : TFT_LIGHTGREY, sel ? TFT_BLUE : TFT_BLACK);
        char line[40];
        snprintf(line, sizeof(line), "%s %s", sel ? ">" : " ", items[i]);
        tft.drawString(line, 14, y, 2);
    }

    drawFooter("Wheel=select  OK=run  Top=back");
}

// ---------------------------------------------------------------------------
// WiFi app: generic status screen (attacks / sniffer)
// ---------------------------------------------------------------------------
void Display::drawInfoScreen(const char *title, const char *l1, const char *l2,
                             const char *l3, const char *footer) {
    tft.fillScreen(TFT_BLACK);
    drawHeader(title);

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(l1, 8, 34, 2);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(l2, 8, 62, 2);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString(l3, 8, 90, 2);

    drawFooter(footer);
}
