#include <Arduino.h>
#include <driver/gpio.h>
#include "pins.h"
#include "display.h"
#include "power.h"
#include "leds.h"
#include "encoder.h"
#include "wifi_app.h"

Display display; // global : partage avec wifi_app
static Power power;
static Leds leds;
static Encoder encoder;
static WifiApp wifiApp;

// Duree d'appui pour eteindre
static const uint32_t LONG_PRESS_MS = 2000;
// Anti-rebond des boutons
static const uint32_t DEBOUNCE_MS = 20;

// Ecrans du firmware
enum Screen { SCR_MENU, SCR_WIFI };
static Screen screen = SCR_MENU;

// Applications du menu principal (la premiere = WiFi)
static const char *const kMenuItems[] = {"WiFi"};
static const int kMenuCount = 1;
static int menuCursor = 0;

// Etat du bouton haut (anti-rebond, compteur, appui long)
static bool userPressed = false;
static uint32_t userLastChangeMs = 0;
static uint32_t userPressStartMs = 0;
static bool backEvent = false;

// Derniers etats connus de l'encodeur (pour detecter les evenements)
static int32_t lastEncPos = 0;
static uint32_t lastClickCount = 0;

void setup() {
    // Retroeclairage eteint en tout premier geste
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

    lastEncPos = encoder.position();
    lastClickCount = encoder.clickCount();

    // Ecran d'accueil : menu principal
    display.drawMainMenu(menuCursor, kMenuItems, kMenuCount);
}

void loop() {
    leds.update();
    encoder.update();

    uint32_t now = millis();

    // --- Bouton haut : anti-rebond, retour au relachement, extinction en appui long
    const bool raw = (digitalRead(BOARD_BTN_USER) == LOW);
    if (raw != userPressed && (now - userLastChangeMs) >= DEBOUNCE_MS) {
        userLastChangeMs = now;
        userPressed = raw;
        if (raw) {
            userPressStartMs = now;
        } else {
            backEvent = true; // appui court : retour
        }
    }

    // Appui maintenu LONG_PRESS_MS : extinction (globale, depuis n'importe quel ecran)
    if (userPressed && raw && (now - userPressStartMs) >= LONG_PRESS_MS) {
        display.clear();
        display.backlight(false);
        while (digitalRead(BOARD_BTN_USER) == LOW) {
            delay(10);
        }
        delay(20);
        power.enterDeepSleep(); // ne rend jamais la main
    }

    bool dirty = false;

    // --- Rotation de la molette
    const int32_t pos = encoder.position();
    const int32_t delta = pos - lastEncPos;
    lastEncPos = pos;
    if (delta != 0) {
        if (screen == SCR_MENU) {
            menuCursor += delta;
            if (menuCursor < 0) menuCursor = 0;
            if (menuCursor > kMenuCount - 1) menuCursor = kMenuCount - 1;
            dirty = true;
        } else {
            wifiApp.onRotate(delta);
        }
    }

    // --- Clic central : ouvrir l'application / rescan
    const uint32_t clicks = encoder.clickCount();
    if (clicks != lastClickCount) {
        lastClickCount = clicks;
        if (screen == SCR_MENU) {
            if (menuCursor == 0) {
                screen = SCR_WIFI;
                wifiApp.enter();
            }
        } else {
            wifiApp.onSelect();
        }
    }

    // --- Retour (bouton haut, appui court)
    if (backEvent) {
        backEvent = false;
        if (screen == SCR_WIFI) {
            wifiApp.leave();
            screen = SCR_MENU;
            dirty = true;
        }
    }

    // --- Affichage
    if (screen == SCR_WIFI) {
        wifiApp.update();
        if (wifiApp.isDirty()) {
            wifiApp.render();
        }
    } else if (dirty) {
        display.drawMainMenu(menuCursor, kMenuItems, kMenuCount);
    }

    // Laisse tourner la tache IDLE (sinon le watchdog redemarre la carte).
    delay(2);
}
