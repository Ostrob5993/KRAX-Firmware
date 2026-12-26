#include <Arduino.h>
#include "pins.h"
#include "display.h"
#include "power.h"
#include "leds.h"

static Display display;
static Power power;
static Leds leds;

// Duree d'un appui long (extinction)
static const uint32_t LONG_PRESS_MS = 2000;
// Duree minimale pour distinguer un appui court d'un rebond
static const uint32_t SHORT_PRESS_MS = 50;

static bool buttonPressed = false;
static uint32_t pressStartMs = 0;
static bool longPressDone = false;

void setup() {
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

    // Les WS2812 sont alimentees par BOARD_PWR_EN : les eteindre proprement
    // des que possible, sinon elles affichent des couleurs aleatoires.
    leds.begin();

    Serial.begin(115200);
    delay(100);
    Serial.printf("BOOT reset_reason=%d wakeup_cause=%d heap=%u\n",
                  (int)esp_reset_reason(), (int)esp_sleep_get_wakeup_cause(),
                  ESP.getFreeHeap());

    bool screenOk = display.begin();
    if (!screenOk) {
        Serial.println("Erreur: ecran non initialise");
    }

    pinMode(BOARD_BTN_USER, INPUT_PULLUP);

    // Le chargeur BQ25896 est initialise pour le suivi batterie (non bloquant)
    if (!power.begin()) {
        Serial.println("Erreur: BQ25896 introuvable (I2C)");
    }

    display.showWaiting("Appuyez sur le bouton");

    // Au reveil par le bouton, celui-ci est encore enfonce : attendre qu'il
    // soit relache pour ne pas l'interpreter comme un appui court.
    while (digitalRead(BOARD_BTN_USER) == LOW) {
        delay(10);
    }
}

void loop() {
    leds.update();

    // Battement de coeur de diagnostic (toutes les 2 s)
    static uint32_t lastBeatMs = 0;
    uint32_t nowBeat = millis();
    if (nowBeat - lastBeatMs >= 2000) {
        lastBeatMs = nowBeat;
        Serial.printf("BEAT t=%lu heap=%u\n", (unsigned long)nowBeat, ESP.getFreeHeap());
    }

    bool low = digitalRead(BOARD_BTN_USER) == LOW;
    uint32_t now = millis();

    // Front descendant : debut d'appui
    if (low && !buttonPressed) {
        buttonPressed = true;
        pressStartMs = now;
        longPressDone = false;
    }

    if (buttonPressed) {
        uint32_t held = now - pressStartMs;

        // Appui maintenu LONG_PRESS_MS : extinction (deep sleep)
        if (!longPressDone && held >= LONG_PRESS_MS) {
            longPressDone = true;
            display.showWaiting("Extinction...");
            Serial.println("Extinction (deep sleep)...");
            delay(200); // laisser le temps d'afficher
            display.backlight(false);
            power.enterDeepSleep(); // ne rend jamais la main
        }

        // Front montant : relachement
        if (!low) {
            buttonPressed = false;
            // Appui court sans action longue deja declenchee
            if (!longPressDone && held >= SHORT_PRESS_MS) {
                display.showTestPassed();
                Serial.println("Test reussi affiche");
            }
        }
    }

    // Laisse tourner la tache IDLE : sans cela le watchdog de tache
    // declenche un redemarrage (~11 s) et l'ecran clignote.
    delay(5);
}
