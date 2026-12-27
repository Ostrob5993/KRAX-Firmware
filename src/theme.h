#pragma once

// ROOT theme: Matrix. Green on black, with a skull drawn with "1" and "0".
// Text only, no images: zero performance cost (the skull is made of digits).
// Every colour used by the UI comes from here (RGB565, built at compile time).

#define ROOT_RGB(r, g, b) \
    ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))

#define ROOT_BG        TFT_BLACK                  // Screen background
#define ROOT_HEADER    TFT_BLACK                  // Title/status bar background
#define ROOT_TEXT      TFT_GREEN                  // Prompt, labels, hints, app lines
#define ROOT_TEXT_DIM  ROOT_RGB(0, 170, 0)        // Unselected items, secondary lines
#define ROOT_ACCENT    TFT_GREEN                  // Selection box
#define ROOT_SEL_TEXT  TFT_BLACK                  // Text on the selection box
#define ROOT_HINT_BAR  ROOT_RGB(0, 24, 0)         // Footer hint bar background
#define ROOT_BAR_ON    TFT_WHITE                  // Battery bars (not charging)
#define ROOT_BAR_OFF   ROOT_RGB(60, 60, 60)       // Empty battery bar
#define ROOT_CHARGE    TFT_GREEN                  // Battery bars while charging

// Menu background (drawn once in PSRAM): dim "matrix rain" + skull watermark.
#define ROOT_RAIN        ROOT_RGB(0, 60, 0)       // Brightest digit of a stream
#define ROOT_SKULL_BONE  ROOT_RGB(0, 120, 0)      // Skull watermark, inner cells
#define ROOT_SKULL_EDGE  ROOT_RGB(0, 60, 0)      // Skull watermark, border cells
// Skull on the power-on screen (bright).
#define ROOT_LOGO_BONE   TFT_GREEN
#define ROOT_LOGO_EDGE   ROOT_RGB(0, 150, 0)
