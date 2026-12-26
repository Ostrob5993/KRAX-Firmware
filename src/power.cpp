#include "power.h"
#include "pins.h"
#include <esp_sleep.h>
#include <driver/rtc_io.h>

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

void Power::enterDeepSleep() {
    // Coupe l'alimentation des peripheriques (CC1101, nRF24, WS2812, SD...)
    digitalWrite(BOARD_PWR_EN, LOW);

    // Reveil par un appui sur le bouton utilisateur (niveau bas).
    // Meme sequence que reference/examples/factory (enterSystemSleepNow).
    pinMode(BOARD_BTN_USER, INPUT_PULLUP);
    rtc_gpio_pullup_en(static_cast<gpio_num_t>(BOARD_BTN_USER));
    rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(BOARD_BTN_USER));
    esp_sleep_enable_ext1_wakeup(1ULL << BOARD_BTN_USER, ESP_EXT1_WAKEUP_ANY_LOW);

    Serial.flush();
    delay(20);
    esp_deep_sleep_start();
}
