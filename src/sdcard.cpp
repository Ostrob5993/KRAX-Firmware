#include "sdcard.h"
#include "pins.h"
#include <SD.h>

static void deselectSpiDevices() {
    pinMode(BOARD_TFT_CS, OUTPUT);
    digitalWrite(BOARD_TFT_CS, HIGH);
    pinMode(BOARD_SD_CS, OUTPUT);
    digitalWrite(BOARD_SD_CS, HIGH);
    pinMode(BOARD_CC1101_CS, OUTPUT);
    digitalWrite(BOARD_CC1101_CS, HIGH);
    pinMode(BOARD_NRF24_CS, OUTPUT);
    digitalWrite(BOARD_NRF24_CS, HIGH);
}

bool SdCard::begin(SPIClass &spi) {
    deselectSpiDevices();
    delay(120); // SD power settle

    static const uint32_t kFrequencies[] = {10000000UL, 4000000UL, 1000000UL};
    for (uint32_t freq : kFrequencies) {
        SD.end();
        deselectSpiDevices();
        delay(20);
        if (SD.begin(BOARD_SD_CS, spi, freq)) {
            _mounted = true;
            deselectSpiDevices();
            return true;
        }
    }
    deselectSpiDevices();
    _mounted = false;
    return false;
}
