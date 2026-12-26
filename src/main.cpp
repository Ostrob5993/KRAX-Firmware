#include <Arduino.h>
#include "pins.h"
#include "display.h"

static Display display;

// Attend un appui (front descendant) sur le bouton utilisateur, avec anti-rebond.
static void waitUserButtonPress() {
    bool lastState = HIGH;
    while (digitalRead(BOARD_BTN_USER) == HIGH) {
        delay(10);
    }
    // Anti-rebond : confirmer l'etat bas pendant 30 ms
    delay(30);
    while (digitalRead(BOARD_BTN_USER) == LOW) {
        delay(10);
    }
    delay(30);
}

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

    Serial.begin(115200);
    delay(100);

    bool screenOk = display.begin();
    if (!screenOk) {
        Serial.println("Erreur: ecran non initialise");
    }

    pinMode(BOARD_BTN_USER, INPUT_PULLUP);

    // Un appui sur le bouton utilisateur affiche l'ecran de test
    display.showWaiting("Appuyez sur le bouton");
    waitUserButtonPress();
    display.showTestPassed();
    Serial.println("Test reussi affiche");
}

void loop() {
    // Rien pour l'instant : boucle non bloquante
}
