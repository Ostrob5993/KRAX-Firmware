#pragma once

// ROOT theme: a root shell on the device. Black screen, red prompt.
// Text only, no images: zero performance cost.
// Every colour used by the UI comes from here (RGB565, built at compile time).

#define ROOT_RGB(r, g, b) \
    ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))

#define ROOT_BG        TFT_BLACK                 // Screen background
#define ROOT_HEADER    TFT_BLACK                 // Title/status bar background
#define ROOT_PROMPT    TFT_RED                   // Title, like a root shell prompt
#define ROOT_ACCENT    ROOT_RGB(200, 0, 0)       // Selection box
#define ROOT_TEXT      TFT_WHITE                 // Selected item, hints, labels
#define ROOT_TEXT_DIM  ROOT_RGB(190, 190, 190)   // Unselected items, secondary lines
#define ROOT_HINT_BAR  ROOT_RGB(28, 28, 28)      // Footer hint bar background
#define ROOT_BAR_OFF   ROOT_RGB(60, 60, 60)      // Empty battery bar
#define ROOT_CHARGE    TFT_GREEN                 // Battery bars while charging
