#pragma once

// ABYSS theme: blood red on black. Text only, no images: zero performance cost.
// Every colour used by the UI comes from here (RGB565, built at compile time).

#define ABYSS_RGB(r, g, b) \
    ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))

#define ABYSS_BG        TFT_BLACK            // Screen background
#define ABYSS_HEADER    TFT_BLACK            // Title/status bar background
#define ABYSS_ACCENT    ABYSS_RGB(200, 0, 0) // Selection box, accent lines
#define ABYSS_TEXT      TFT_WHITE            // Title, selected item, hints
#define ABYSS_TEXT_DIM  ABYSS_RGB(190, 190, 190) // Unselected items, secondary lines
#define ABYSS_HINT_BAR  ABYSS_RGB(28, 28, 28)    // Footer hint bar background
#define ABYSS_BAR_OFF   ABYSS_RGB(60, 60, 60)     // Empty battery bar
#define ABYSS_CHARGE    TFT_GREEN            // Battery bars while charging
