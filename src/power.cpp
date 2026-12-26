#include "power.h"
#include "pins.h"
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <driver/gpio.h>

bool Power::begin() {
    ready = ppm.init(Wire, BOARD_I2C_SDA, BOARD_I2C_SCL, BQ25896_SLAVE_ADDRESS);
    return ready;
}

void Power::enterDeepSleep() {
    // Coupe l'alimentation des peripheriques (CC1101, nRF24, WS2812, SD...)
    digitalWrite(BOARD_PWR_EN, LOW);

    // Fige a LOW PWR_EN et le retroeclairage pendant le deep sleep ET pendant
    // tout le reset du reveil : le retroeclairage reste physiquement eteint
    // jusqu'a ce que l'ecran soit nettoye (aucun residu rouge possible).
    gpio_deep_sleep_hold_dis();
    gpio_hold_en(static_cast<gpio_num_t>(BOARD_PWR_EN));
    gpio_hold_en(static_cast<gpio_num_t>(BOARD_TFT_BL));
    gpio_deep_sleep_hold_en();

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
