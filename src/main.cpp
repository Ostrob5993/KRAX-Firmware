#include <Arduino.h>
#include <driver/gpio.h>
#include "pins.h"
#include "display.h"
#include "power.h"
#include "leds.h"
#include "encoder.h"
#include "version.h"

// Minimal base: power on/off, wheel, center click, top button.
// The screen only counts the inputs, to check that they work.

static Display display;
static Power power;
static Leds leds;
static Encoder encoder;

static const uint32_t LONG_PRESS_MS = 2000;   // top button held = power off
static const uint32_t DEBOUNCE_MS = 20;

static int32_t wheel = 0;        // net detents (+ = clockwise)
static uint32_t clicks = 0;      // center clicks
static uint32_t tops = 0;        // short presses of the top button
static int32_t lastPos = 0;
static uint32_t lastClicks = 0;
static bool topPressed = false;
static uint32_t topLastChangeMs = 0;
static uint32_t topPressStartMs = 0;

static void drawScreen() {
    static char l2[20], l3[20], l4[20];
    snprintf(l2, sizeof(l2), "Wheel: %ld", (long)wheel);
    snprintf(l3, sizeof(l3), "Click: %lu", (unsigned long)clicks);
    snprintf(l4, sizeof(l4), "Top: %lu", (unsigned long)tops);
    display.showLines("ROOT " ROOT_VERSION, l2, l3, l4, "Hold top 2 s = off");
}

static void powerOff() {
    display.showLines("Powering off...");
    while (digitalRead(BOARD_BTN_USER) == LOW) {
        delay(10);
    }
    delay(150);  // let the message stay visible briefly
    display.clear();
    display.backlight(false);
    leds.off();
    delay(20);
    power.enterDeepSleep();  // never returns
}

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
    leds.off();

    pinMode(BOARD_BTN_USER, INPUT_PULLUP);
    encoder.begin();

    Serial.begin(115200);
    Serial.printf("BOOT reason=%d wake=%d\n",
                  (int)esp_reset_reason(), (int)esp_sleep_get_wakeup_cause());

    // On wake-up by the button, it is still held: wait for release
    while (digitalRead(BOARD_BTN_USER) == LOW) {
        delay(10);
    }

    lastPos = encoder.position();
    lastClicks = encoder.clickCount();
    drawScreen();
}

void loop() {
    leds.update();
    encoder.update();
    const uint32_t now = millis();
    bool redraw = false;

    // --- Wheel: net position in detents
    const int32_t pos = encoder.position();
    if (pos != lastPos) {
        wheel += pos - lastPos;
        lastPos = pos;
        redraw = true;
    }

    // --- Center click
    const uint32_t clickCount = encoder.clickCount();
    if (clickCount != lastClicks) {
        clicks += clickCount - lastClicks;
        lastClicks = clickCount;
        redraw = true;
    }

    // --- Top button: debounce, long press = power off, short press = counted
    const bool raw = (digitalRead(BOARD_BTN_USER) == LOW);
    if (raw != topPressed && (now - topLastChangeMs) >= DEBOUNCE_MS) {
        topLastChangeMs = now;
        topPressed = raw;
        if (raw) {
            topPressStartMs = now;
        } else if ((now - topPressStartMs) < LONG_PRESS_MS) {
            tops++;
            redraw = true;
        }
    }
    if (topPressed && raw && (now - topPressStartMs) >= LONG_PRESS_MS) {
        powerOff();
    }

    if (redraw) drawScreen();

    // Let the IDLE task run (otherwise the watchdog reboots the board).
    delay(2);
}
