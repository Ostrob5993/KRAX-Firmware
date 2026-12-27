#pragma once

// Power module: power off (deep sleep), wake on the user button.
class Power {
public:
    // Power off: peripherals cut, deep sleep, wake on user button press.
    // Never returns.
    void enterDeepSleep();
};
