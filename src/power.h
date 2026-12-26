#pragma once
#define XPOWERS_CHIP_BQ25896
#include <XPowersLib.h>
#include <bq27220.h>

// Battery / charger snapshot.
struct PowerStatus {
    int batteryPercent = -1; // -1 = unknown
    bool charging = false;
    bool vbus = false;
};

// Power module: BQ25896 charger + BQ27220 gauge over I2C and deep sleep.
class Power {
public:
    // Initializes I2C, BQ25896 and BQ27220.
    bool begin();
    // Refreshes battery percent / charging / VBUS status.
    void update();
    // Current snapshot.
    const PowerStatus &status() const { return _status; }
    // Power off: peripherals cut, deep sleep, wake on user button press.
    // Never returns.
    void enterDeepSleep();

private:
    XPowersPPM ppm;
    BQ27220 gauge;
    bool ready = false;
    bool gaugeReady = false;
    PowerStatus _status;
};
