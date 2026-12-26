#include "power.h"
#include "pins.h"
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <driver/gpio.h>

bool Power::begin() {
    ready = ppm.init(Wire, BOARD_I2C_SDA, BOARD_I2C_SCL, BQ25896_SLAVE_ADDRESS);

    // BQ27220 fuel gauge (I2C 0x55, same bus). Same init sequence as the
    // LilyGO factory firmware.
    gauge.begin();
    gauge.setDefaultCapacity(1300);
    delay(120);
    gaugeReady = false;
    for (uint8_t attempt = 0; attempt < 3 && !gaugeReady; attempt++) {
        gaugeReady = gauge.init();
        if (!gaugeReady) delay(120);
    }
    Serial.printf("POWER pmu=%d gauge=%d\n", (int)ready, (int)gaugeReady);

    update();
    return ready;
}

void Power::update() {
    if (ready) {
        _status.vbus = ppm.isVbusIn();
        const auto chg = ppm.chargeStatus();
        _status.charging = (chg == XPowersPPM::CHARGE_STATE_PRE_CHARGE ||
                            chg == XPowersPPM::CHARGE_STATE_FAST_CHARGE);
    }
    if (gaugeReady) {
        const uint16_t soc = gauge.getStateOfCharge();
        if (soc <= 100) {
            _status.batteryPercent = (int)soc;
        }
    }
}

void Power::enterDeepSleep() {
    // Cut peripheral power (CC1101, nRF24, WS2812, SD...)
    digitalWrite(BOARD_PWR_EN, LOW);

    // Latch PWR_EN and the backlight LOW during deep sleep AND during the
    // whole wake-up reset: the backlight stays physically off until the
    // screen has been cleared (no red garbage possible).
    gpio_deep_sleep_hold_dis();
    gpio_hold_en(static_cast<gpio_num_t>(BOARD_PWR_EN));
    gpio_hold_en(static_cast<gpio_num_t>(BOARD_TFT_BL));
    gpio_deep_sleep_hold_en();

    // Wake on a user button press (low level).
    // Same sequence as reference/examples/factory (enterSystemSleepNow).
    pinMode(BOARD_BTN_USER, INPUT_PULLUP);
    rtc_gpio_pullup_en(static_cast<gpio_num_t>(BOARD_BTN_USER));
    rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(BOARD_BTN_USER));
    esp_sleep_enable_ext1_wakeup(1ULL << BOARD_BTN_USER, ESP_EXT1_WAKEUP_ANY_LOW);

    Serial.flush();
    delay(20);
    esp_deep_sleep_start();
}
