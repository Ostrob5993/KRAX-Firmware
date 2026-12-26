// All project pins are defined here (AGENTS.md: no hardcoded pins elsewhere).
// Source: reference/examples/utilities.h
#pragma once

#define BOARD_PWR_EN      15  // Peripheral power rail, active HIGH
#define BOARD_BTN_USER     6  // User button (next to the 2.4G antenna)

// Rotary encoder (wheel)
#define BOARD_ENC_A        4  // Channel A
#define BOARD_ENC_B        5  // Channel B
#define BOARD_ENC_KEY      0  // Center click (also boot pin: never force it)

// Shared SPI chip selects (SCK 11 / MOSI 9 / MISO 10)
#define BOARD_TFT_CS      41  // ST7789 display (TFT_CS in the TFT_eSPI setup)
#define BOARD_TFT_BL      21  // Display backlight (LOW = off)
#define BOARD_CC1101_CS   12
#define BOARD_SD_CS       13
#define BOARD_NRF24_CS    44

// Shared I2C bus (PN532, BQ25896, BQ27220)
#define BOARD_I2C_SDA      8
#define BOARD_I2C_SCL     18

// WS2812/WS2813 LEDs (x8, powered by BOARD_PWR_EN)
#define BOARD_WS2812_NUM    8
#define BOARD_WS2812_DATA  14
