#include <Arduino.h>
#include <driver/gpio.h>
#include "pins.h"
#include "display.h"
#include "power.h"
#include "leds.h"

static Display display;
static Power power;
static Leds leds;

// Duree d'appui pour eteindre
static const uint32_t LONG_PRESS_MS = 2000;

void setup() {
    // Fin du verrouillage deep sleep de la session precedente
    gpio_deep_sleep_hold_dis();

    // Tout premier geste : retroeclairage eteint, pour ne jamais montrer
    // la GRAM de l'ancienne session ni les residus d'initialisation.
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
    // des que possible, sinon elles affichent des couleurs aleatoires.
    leds.begin();

    pinMode(BOARD_BTN_USER, INPUT_PULLUP);
    power.begin(); // suivi batterie (non bloquant)

    Serial.begin(115200);
    Serial.printf("BOOT reason=%d wake=%d\n",
                  (int)esp_reset_reason(), (int)esp_sleep_get_wakeup_cause());

    // Au reveil par le bouton, celui-ci est encore enfonce : attendre qu'il
    // soit relache avant d'armer la detection d'appui long.
    while (digitalRead(BOARD_BTN_USER) == LOW) {
        delay(10);
    }
}

void loop() {
    leds.update();

    static bool buttonPressed = false;
    static uint32_t pressStartMs = 0;

    bool low = digitalRead(BOARD_BTN_USER) == LOW;
    uint32_t now = millis();

    if (low && !buttonPressed) {
        buttonPressed = true;
        pressStartMs = now;
    }

    if (buttonPressed) {
        // Appui maintenu LONG_PRESS_MS : extinction (sans texte)
        if (low && now - pressStartMs >= LONG_PRESS_MS) {
            // Vide la GRAM puis eteint le retroeclairage : l'ecran s'eteint
            // proprement et rien n'est visible au rallumage.
            display.clear();
            display.backlight(false);
            Serial.println("Extinction...");

            // Attendre le relachement AVANT d'armer le reveil : celui-ci se
            // declenche sur niveau bas, donc un bouton encore enfonce
            // reveillerait la carte instantanement.
            while (digitalRead(BOARD_BTN_USER) == LOW) {
                delay(10);
            }
            delay(20); // anti-rebond au relachement

            power.enterDeepSleep(); // ne rend jamais la main
        }
        if (!low) {
            buttonPressed = false;
        }
    }

    // Laisse tourner la tache IDLE (sinon le watchdog redemarre la carte).
    delay(5);
}
