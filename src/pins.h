// Toutes les broches du projet sont definies ici (AGENTS.md : aucune broche
// en dur ailleurs). Source : reference/examples/utilities.h
#pragma once

#define BOARD_PWR_EN      15  // Alimentation des peripheriques, actif a HIGH
#define BOARD_BTN_USER     6  // Bouton utilisateur (pres de l'antenne 2,4G)

// Encodeur rotatif (molette)
#define BOARD_ENC_A        4  // Broche A
#define BOARD_ENC_B        5  // Broche B
#define BOARD_ENC_KEY      0  // Clic central (aussi broche de boot : ne pas forcer)

// CS des peripheriques SPI partages (SCK 11 / MOSI 9 / MISO 10)
#define BOARD_TFT_CS      41  // ecran ST7789 (TFT_CS dans la config TFT_eSPI)
#define BOARD_TFT_BL      21  // retroeclairage de l'ecran (LOW = eteint)
#define BOARD_CC1101_CS   12
#define BOARD_SD_CS       13
#define BOARD_NRF24_CS    44

// I2C partage (PN532, BQ25896, BQ27220)
#define BOARD_I2C_SDA      8
#define BOARD_I2C_SCL     18

// LED WS2812/WS2813 (x8, alimentees par BOARD_PWR_EN)
#define BOARD_WS2812_NUM    8
#define BOARD_WS2812_DATA  14
