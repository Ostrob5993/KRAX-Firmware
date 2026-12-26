#include <Arduino.h>
#include <driver/gpio.h>
#include "pins.h"
#include "display.h"
#include "power.h"
#include "leds.h"
#include "encoder.h"

Display display;
static Power power;
static Leds leds;
static Encoder encoder;

// Hold duration to power off
static const uint32_t LONG_PRESS_MS = 2000;
// Button debounce
static const uint32_t DEBOUNCE_MS = 20;

// Main menu apps (placeholder until apps are added)
static const char *const kMenuItems[] = {"WiFi"};
static const int kMenuCount = 1;
static int menuCursor = 0;

// Top button state (debounce, long press)
static bool userPressed = false;
static uint32_t userLastChangeMs = 0;
static uint32_t userPressStartMs = 0;

// Last known encoder states (to detect events)
static int32_t lastEncPos = 0;
static uint32_t lastClickCount = 0;

void setup() {
    // Backlight off as the very first action
    pinMode(BOARD_TFT_BL, OUTPUT);
    digitalWrite(BOARD_TFT_BL, LOW);

    // Shared SPI chip selects HIGH first, THEN power on (AGENTS.md)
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

    // Screen initialized first: clean black, then backlight on
    display.begin();

    // WS2812 LEDs are powered by BOARD_PWR_EN: turn them off cleanly
    leds.begin();

    pinMode(BOARD_BTN_USER, INPUT_PULLUP);
    encoder.begin();

    Serial.begin(115200);
    Serial.printf("BOOT reason=%d wake=%d\n",
                  (int)esp_reset_reason(), (int)esp_sleep_get_wakeup_cause());

    // On wake-up by the button, it is still held: wait for release
    while (digitalRead(BOARD_BTN_USER) == LOW) {
        delay(10);
    }

    lastEncPos = encoder.position();
    lastClickCount = encoder.clickCount();

    // Power-on message, then main menu
    display.showMessage("Powering on...");
    delay(800);
    display.drawMainMenu(menuCursor, kMenuItems, kMenuCount);
}

void loop() {
    leds.update();
    encoder.update();

    uint32_t now = millis();
    bool dirty = false;

    // --- Top button: debounce, power off on long press
    const bool raw = (digitalRead(BOARD_BTN_USER) == LOW);
    if (raw != userPressed && (now - userLastChangeMs) >= DEBOUNCE_MS) {
        userLastChangeMs = now;
        userPressed = raw;
        if (raw) {
            userPressStartMs = now;
        }
        // short press (back) will be handled when apps need it
    }

    // Held for LONG_PRESS_MS: power off (global)
    if (userPressed && raw && (now - userPressStartMs) >= LONG_PRESS_MS) {
        display.showMessage("Powering off...");
        while (digitalRead(BOARD_BTN_USER) == LOW) {
            delay(10);
        }
        delay(150); // let the message stay visible briefly
        display.clear();
        display.backlight(false);
        delay(20);
        power.enterDeepSleep(); // never returns
    }

    // --- Wheel rotation: move the menu cursor
    const int32_t pos = encoder.position();
    const int32_t delta = pos - lastEncPos;
    lastEncPos = pos;
    if (delta != 0) {
        menuCursor += delta;
        if (menuCursor < 0) menuCursor = 0;
        if (menuCursor > kMenuCount - 1) menuCursor = kMenuCount - 1;
        dirty = true;
    }

    // --- Center click: consume the event (apps will hook here)
    const uint32_t clicks = encoder.clickCount();
    if (clicks != lastClickCount) {
        lastClickCount = clicks;
    }

    if (dirty) {
        display.drawMainMenu(menuCursor, kMenuItems, kMenuCount);
    }

    // Let the IDLE task run (otherwise the watchdog reboots the board).
    delay(2);
}
