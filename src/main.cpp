#include <Arduino.h>
#include <driver/gpio.h>
#include "pins.h"
#include "display.h"
#include "power.h"
#include "leds.h"
#include "encoder.h"
#include "sdcard.h"
#include "version.h"

Display display;
static Power power;
static Leds leds;
static Encoder encoder;
static SdCard sdcard;

// Hold duration to power off
static const uint32_t LONG_PRESS_MS = 2000;
// Button debounce
static const uint32_t DEBOUNCE_MS = 20;

// Minimal menu: single placeholder entry (WiFi app will be rebuilt step by step).
static const char *const kMenuItems[] = {"WiFi"};
static const int kMenuCount = 1;
static int mainCursor = 0;
static bool wifiOpen = false;

static const char *const kMainHint = "Wheel=select  OK=open  2s=off";
static const char *const kAppHint = "Top=back";

// Top button state (debounce, long press)
static bool userPressed = false;
static uint32_t userLastChangeMs = 0;
static uint32_t userPressStartMs = 0;

// Last known encoder states (to detect events)
static int32_t lastEncPos = 0;
static uint32_t lastClickCount = 0;
static uint32_t lastStatusPollMs = 0;

static void drawMain() {
    display.drawMenu("root:~#", mainCursor, kMenuItems, kMenuCount, 1, kMainHint);
}

static DeviceStatus currentStatus() {
    DeviceStatus st;
    st.sd = sdcard.mounted();
    st.usb = HWCDC::isPlugged();
    st.charging = power.status().charging;
    st.battery = power.status().batteryPercent;
    return st;
}

static void refreshStatus() {
    power.update();
    display.setStatus(currentStatus());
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

    // Power-on message, then init status hardware while it is displayed
    display.showMessage("Powering on...");
    power.begin();
    sdcard.begin(display.spi());
    refreshStatus();
    delay(800);
    drawMain();
    lastStatusPollMs = millis();
}

void loop() {
    leds.update();
    encoder.update();

    uint32_t now = millis();

    // --- Top button: debounce, short press = back, long press = power off
    const bool raw = (digitalRead(BOARD_BTN_USER) == LOW);
    if (raw != userPressed && (now - userLastChangeMs) >= DEBOUNCE_MS) {
        userLastChangeMs = now;
        userPressed = raw;
        if (raw) {
            userPressStartMs = now;
        } else {
            // Released (long press goes to deep sleep while still held): back
            if (wifiOpen) {
                wifiOpen = false;
                drawMain();
            }
        }
    }

    // Held for LONG_PRESS_MS: power off (global)
    if (userPressed && raw && (now - userPressStartMs) >= LONG_PRESS_MS) {
        leds.off();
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

    // --- Wheel rotation: move the cursor in menus (smooth animation)
    const int32_t pos = encoder.position();
    const int32_t delta = pos - lastEncPos;
    lastEncPos = pos;
    if (delta != 0 && !wifiOpen) {
        int next = mainCursor + delta;
        if (next < 0) next = 0;
        if (next > kMenuCount - 1) next = kMenuCount - 1;
        if (next != mainCursor) {
            mainCursor = next;
            display.setMenuCursor(next);
        }
    }

    // --- Center click: open the selected entry
    const uint32_t clicks = encoder.clickCount();
    if (clicks != lastClickCount) {
        lastClickCount = clicks;
        if (!wifiOpen) {
            wifiOpen = true;
            display.drawApp("WiFi", "No tool yet", nullptr, nullptr, kAppHint);
        }
    }

    // --- Battery / USB / SD status poll (1 s)
    if (now - lastStatusPollMs >= 1000) {
        lastStatusPollMs = now;
        refreshStatus();
    }

    // --- Smooth menu animation frame (75 Hz target)
    display.updateMenuAnimation();

    // Let the IDLE task run (otherwise the watchdog reboots the board).
    delay(display.menuAnimating() ? 1 : 2);
}
