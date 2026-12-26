#include "power.h"
#include "pins.h"

bool Power::begin() {
    ready = ppm.init(Wire, BOARD_I2C_SDA, BOARD_I2C_SCL, BQ25896_SLAVE_ADDRESS);
    return ready;
}

bool Power::isUsbPowered() {
    if (!ready) {
        return false;
    }
    return ppm.isVbusIn();
}

void Power::shutdown() {
    if (!ready) {
        return;
    }
    ppm.shutdown();
}
