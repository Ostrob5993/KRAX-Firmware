#include <Arduino.h>
#include <driver/gpio.h>
#include "pins.h"
#include "display.h"
#include "power.h"
#include "leds.h"
#include "encoder.h"

static Display display;
static Power power;
static Leds leds;
static Encoder encoder;

// Duree d'appui pour eteindre
static const uint32_t LONG_PRESS_MS = 2000;
// Anti-rebond des boutons
static const uint32_t DEBOUNCE_MS = 20;

// Etat du bouton utilisateur (anti-rebond, compteur, appui long)
static bool userPressed = false;
static uint32_t userLastChangeMs = 0;
static uint32_t userPressStartMs = 0;
static uint32_t userCount = 0;

void setup() {
    // Ne PAS liberer les verrous (retroeclairage) avant que l'ecran soit pret.
    // Tout premier geste : retroeclairage eteint.
    pinMode(BOARD_TFT_BL, OUTPUT);
    digitalWrite(BOARD_TFT_BL, LOW);

    // CS des peripheriques SPI partages a HIGH, PUIS alimentation (AGENTS.md)
    pinMode(BOARD_TFT_CS, OUTPUT);
    digitalWrite(BOARD_TFT_CS, HIGH);
    pinMode(BOARD_CC1101_CS, OUTPUT);
    digitalWrite(BOARD_CC1101_CS, HIGH);
    pinMode(BOARD_SD_CS, OUTPUT);
    digitalWrite(BOARD_SD_CS, HIGH);
    pinMode(BOARD_NRF24_CS, OUTPUT);
    digitalWrite(BOARD_NRF24_CS, HIGH);
    pinMode(BOARD_PWR_EN, OUTPUT);
    digitalWrite(BOARD_PWR_EN, HIGH);
    gpio_hold_dis(static_cast<gpio_num_t>(BOARD_PWR_EN));

    // Ecran initialise en premier : noir propre, puis retroeclairage rallume
    display.begin();

    // Les WS2812 sont alimentees par BOARD_PWR_EN : les eteindre proprement
    leds.begin();

    pinMode(BOARD_BTN_USER, INPUT_PULLUP);
    encoder.begin();
    power.begin(); // suivi batterie (non bloquant)

    Serial.begin(115200);
    Serial.printf("BOOT reason=%d wake=%d\n",
                  (int)esp_reset_reason(), (int)esp_sleep_get_wakeup_cause());

    // Au reveil par le bouton, celui-ci est encore enfonce : attendre qu'il
    // soit relache avant d'armer la detection.
    while (digitalRead(BOARD_BTN_USER) == LOW) {
        delay(10);
    }

    // Premier affichage de l'ecran de test
    InputTestState init = {0, 0, 0, 0, false, 0, false, 0};
    display.drawInputTest(init);
}

void loop() {
    leds.update();
    encoder.update();

    uint32_t now = millis();

    // Bouton utilisateur : anti-rebond (meme filtre que le clic central)
    const bool raw = (digitalRead(BOARD_BTN_USER) == LOW);
    if (raw != userPressed && (now - userLastChangeMs) >= DEBOUNCE_MS) {
        userLastChangeMs = now;
        userPressed = raw;
        if (raw) {
            userCount++;
            userPressStartMs = now;
        }
    }

    // Ecran de test : on ne redessine que si quelque chose a change
    static InputTestState last = {-1, 0, 0, 2, false, 0, false, 0};
    InputTestState cur = {
        encoder.position(),
        encoder.countCW(),
        encoder.countCCW(),
        encoder.lastDirection(),
        encoder.clickPressed(),
        encoder.clickCount(),
        userPressed,
        userCount
    };
    if (cur.encPos != last.encPos || cur.encCw != last.encCw ||
        cur.encCcw != last.encCcw || cur.encDir != last.encDir ||
        cur.clickDown != last.clickDown || cur.clickCount != last.clickCount ||
        cur.userDown != last.userDown || cur.userCount != last.userCount) {
        display.drawInputTest(cur);
        last = cur;
        Serial.printf("ENC pos=%ld cw=%lu ccw=%lu dir=%d | clic=%d (%lu) | user=%d (%lu)\n",
                      (long)cur.encPos, (unsigned long)cur.encCw, (unsigned long)cur.encCcw,
                      (int)cur.encDir, (int)cur.clickDown, (unsigned long)cur.clickCount,
                      (int)cur.userDown, (unsigned long)cur.userCount);
    }

    // Appui maintenu LONG_PRESS_MS sur le bouton utilisateur : extinction
    if (userPressed && raw && (now - userPressStartMs) >= LONG_PRESS_MS) {
        display.clear();
        display.backlight(false);

        // Attendre le relachement avant de dormir : le reveil se
        // declenche sur niveau bas du bouton.
        while (digitalRead(BOARD_BTN_USER) == LOW) {
            delay(10);
        }
        delay(20);
        power.enterDeepSleep(); // ne rend jamais la main
    }

    // Laisse tourner la tache IDLE (sinon le watchdog redemarre la carte).
    delay(2);
}
