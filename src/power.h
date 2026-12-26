#pragma once
#define XPOWERS_CHIP_BQ25896
#include <XPowersLib.h>

// Power module: BQ25896 charger/gauge over I2C and deep sleep handling.
class Power {
public:
    // Initializes I2C and the BQ25896. false if the chip does not answer.
    bool begin();
    // Power off: peripherals cut, deep sleep, wake on user button press.
    // Never returns.
    void enterDeepSleep();

private:
    XPowersPPM ppm;
    bool ready = false;
};
