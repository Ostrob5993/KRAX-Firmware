#include <Arduino.h>
#include <cstdio>
#include <cstring>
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
// Refresh period for live apps (Clock, Diagnostics)
static const uint32_t APP_UPDATE_MS = 100;

// App ids: main menu indices 0..8, Settings = 9, Settings apps 10..14.
enum AppId : uint8_t {
    APP_WIFI = 0, APP_BLE, APP_CC1101, APP_NRF24, APP_NFC,
    APP_IR, APP_AUDIO, APP_LEDS, APP_DIAG, APP_SETTINGS,
    APP_FLASHLIGHT, APP_SD, APP_BATTERY, APP_CLOCK, APP_ABOUT
};

static const char *const kMainItems[] = {
    "WiFi", "BLE", "CC1101", "nRF24", "NFC",
    "IR", "Audio", "LEDs", "Diagnostics", "Settings"
};
static const int kMainCount = 10;

static const char *const kSettingsItems[] = {
    "Flashlight", "SD", "Battery", "Clock", "About"
};
static const int kSettingsCount = 5;

static const char *const kMainHint = "Wheel=select  OK=open  2s=off";
static const char *const kMenuHint = "Wheel=select  OK=open  Top=back";
static const char *const kAppHint = "Top=back";

enum class UiState : uint8_t { MAIN, SETTINGS, APP };

static UiState uiState = UiState::MAIN;
static UiState appParent = UiState::MAIN;
static int mainCursor = 0;
static int settingsCursor = 0;
static int currentApp = -1;
static const char *currentAppTitle = "";
static uint32_t lastAppUpdateMs = 0;
static uint32_t lastStatusPollMs = 0;
static char lastLine1[64] = {0};
static char lastLine2[64] = {0};
static char lastLine3[64] = {0};

// Top button state (debounce, long press)
static bool userPressed = false;
static uint32_t userLastChangeMs = 0;
static uint32_t userPressStartMs = 0;

// Last known encoder states (to detect events)
static int32_t lastEncPos = 0;
static uint32_t lastClickCount = 0;

static void drawMain() {
    display.drawMenu("ABYSS", mainCursor, kMainItems, kMainCount, 2, kMainHint);
}

static void drawSettings() {
    display.drawMenu("Settings", settingsCursor, kSettingsItems, kSettingsCount, 1, kMenuHint);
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

// Builds the 3 text lines for the current app; returns false for empty lines.
static void refreshApp(bool force) {
    char l1[64] = {0};
    char l2[64] = {0};
    char l3[64] = {0};

    if (currentApp == APP_FLASHLIGHT) {
        snprintf(l1, sizeof(l1), "On");
        snprintf(l2, sizeof(l2), "Top=back turns off");
    } else if (currentApp == APP_DIAG) {
        snprintf(l1, sizeof(l1), "Enc: %ld  Click: %lu",
                 (long)encoder.position(), (unsigned long)encoder.clickCount());
        snprintf(l2, sizeof(l2), "Top: %s  Heap: %uK",
                 userPressed ? "down" : "up", (unsigned)(ESP.getFreeHeap() / 1024));
        snprintf(l3, sizeof(l3), "Uptime: %lus", (unsigned long)(millis() / 1000));
    } else if (currentApp == APP_CLOCK) {
        const uint32_t s = millis() / 1000;
        snprintf(l1, sizeof(l1), "%02lu:%02lu:%02lu",
                 (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60),
                 (unsigned long)(s % 60));
        snprintf(l2, sizeof(l2), "Uptime since boot");
        snprintf(l3, sizeof(l3), "No RTC");
    } else if (currentApp == APP_ABOUT) {
        snprintf(l1, sizeof(l1), "ABYSS - Firmware %s", ABYSS_VERSION);
        snprintf(l2, sizeof(l2), "T-Embed CC1101 Plus");
        snprintf(l3, sizeof(l3), "ESP32-S3 16MB flash 8MB PSRAM");
    } else if (currentApp == APP_SD) {
        snprintf(l1, sizeof(l1), sdcard.mounted() ? "Card detected" : "No card");
        snprintf(l2, sizeof(l2), "Micro SD");
    } else if (currentApp == APP_BATTERY) {
        const PowerStatus &ps = power.status();
        if (ps.batteryPercent >= 0) {
            snprintf(l1, sizeof(l1), "%d%%", ps.batteryPercent);
        } else {
            snprintf(l1, sizeof(l1), "--%%");
        }
        snprintf(l2, sizeof(l2), ps.charging ? "Charging" : (ps.vbus ? "USB power" : "On battery"));
    } else {
        snprintf(l1, sizeof(l1), "No tool yet");
    }

    if (!force && strcmp(l1, lastLine1) == 0 &&
        strcmp(l2, lastLine2) == 0 && strcmp(l3, lastLine3) == 0) {
        return;
    }
    snprintf(lastLine1, sizeof(lastLine1), "%s", l1);
    snprintf(lastLine2, sizeof(lastLine2), "%s", l2);
    snprintf(lastLine3, sizeof(lastLine3), "%s", l3);
    display.drawApp(currentAppTitle, l1, l2, l3, kAppHint);
}

static void enterApp(int app, UiState parent, const char *title) {
    currentApp = app;
    appParent = parent;
    currentAppTitle = title;
    uiState = UiState::APP;
    lastLine1[0] = lastLine2[0] = lastLine3[0] = 0;
    if (app == APP_FLASHLIGHT) {
        leds.setAll(CRGB::White, 150);
    }
    lastAppUpdateMs = millis();
    refreshApp(true);
}

static void exitApp() {
    if (currentApp == APP_FLASHLIGHT) {
        leds.off();
    }
    uiState = appParent;
    currentApp = -1;
    if (uiState == UiState::SETTINGS) {
        drawSettings();
    } else {
        drawMain();
    }
}

static void goBack() {
    if (uiState == UiState::APP) {
        exitApp();
    } else if (uiState == UiState::SETTINGS) {
        uiState = UiState::MAIN;
        drawMain();
    }
}

static void openSelected() {
    if (uiState == UiState::MAIN) {
        if (mainCursor == APP_SETTINGS) {
            uiState = UiState::SETTINGS;
            drawSettings();
        } else {
            enterApp(mainCursor, UiState::MAIN, kMainItems[mainCursor]);
        }
    } else if (uiState == UiState::SETTINGS) {
        const int app = APP_FLASHLIGHT + settingsCursor;
        enterApp(app, UiState::SETTINGS, kSettingsItems[settingsCursor]);
    }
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
            goBack();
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
    if (delta != 0) {
        if (uiState == UiState::MAIN) {
            const int next = mainCursor + delta;
            mainCursor = next < 0 ? 0 : (next > kMainCount - 1 ? kMainCount - 1 : next);
            display.setMenuCursor(mainCursor);
        } else if (uiState == UiState::SETTINGS) {
            const int next = settingsCursor + delta;
            settingsCursor = next < 0 ? 0 : (next > kSettingsCount - 1 ? kSettingsCount - 1 : next);
            display.setMenuCursor(settingsCursor);
        }
    }

    // --- Center click: open the selected entry
    const uint32_t clicks = encoder.clickCount();
    if (clicks != lastClickCount) {
        lastClickCount = clicks;
        if (uiState != UiState::APP) {
            openSelected();
        }
    }

    // --- Live app refresh (Clock, Diagnostics)
    if (uiState == UiState::APP && (currentApp == APP_CLOCK || currentApp == APP_DIAG)) {
        const uint32_t period = (currentApp == APP_CLOCK) ? 1000 : APP_UPDATE_MS;
        if (now - lastAppUpdateMs >= period) {
            lastAppUpdateMs = now;
            refreshApp(false);
        }
    }

    // --- Battery / USB / SD status poll (1 s)
    if (now - lastStatusPollMs >= 1000) {
        lastStatusPollMs = now;
        refreshStatus();
        if (uiState == UiState::APP && (currentApp == APP_BATTERY || currentApp == APP_SD)) {
            refreshApp(false);
        }
    }

    // --- Smooth menu animation frame (75 Hz target)
    display.updateMenuAnimation();

    // Let the IDLE task run (otherwise the watchdog reboots the board).
    delay(display.menuAnimating() ? 1 : 2);
}
