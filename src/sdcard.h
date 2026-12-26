#pragma once
#include <Arduino.h>
#include <SPI.h>

// Micro SD card module (shared SPI bus).
class SdCard {
public:
    // Tries to mount the card (10 MHz, 4 MHz, 1 MHz). true if mounted.
    bool begin(SPIClass &spi);
    // true if a card is mounted.
    bool mounted() const { return _mounted; }

private:
    bool _mounted = false;
};
