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
#include "badusb.h"
#include "wifi_tools.h"
#include <USB.h>

Display display;
static Power power;
static Leds leds;
static Encoder encoder;
static SdCard sdcard;
static BadUsb badUsb;
static WifiTools wifiTools;
static uint8_t wifiToolId = WT_NONE;

// Hold duration to power off
static const uint32_t LONG_PRESS_MS = 2000;
// Button debounce
static const uint32_t DEBOUNCE_MS = 20;
// Refresh period for live apps (Clock, Diagnostics)
static const uint32_t APP_UPDATE_MS = 100;

// Functional app kinds (others are placeholders until implemented).
enum AppKind : uint8_t {
    APP_NONE = 0, APP_DIAG, APP_FLASHLIGHT, APP_SD, APP_BATTERY,
    APP_CLOCK, APP_ABOUT, APP_LEDS, APP_BADUSB, APP_WIFI_TOOL
};

enum MenuId : uint8_t {
    MENU_MAIN = 0, MENU_WIFI, MENU_BLE, MENU_CC1101, MENU_NRF24,
    MENU_NFC, MENU_IR, MENU_USB, MENU_SETTINGS, MENU_COUNT
};

struct MenuDef {
    const char *title;
    const char *const *items;
    int count;
    const char *hint;
};

static const char *const kMainItems[] = {
    "WiFi", "BLE", "CC1101", "nRF24", "NFC",
    "IR", "USB", "Diagnostics", "Settings"
};
static const char *const kWifiItems[] = {
    "Deauther", "Evil Portal", "Beacon Spam", "Probe Sniff",
    "PCAP Sniff", "WPA Cracker", "WiFi Analyzer"
};
static const char *const kBleItems[] = {
    "BLE Scanner", "BLE Spam", "BadBT", "BLE Logger"
};
static const char *const kCc1101Items[] = {
    "Capture", "Replay", "Freq Analyzer", "Jammer", "Brute Force"
};
static const char *const kNrfItems[] = {
    "MouseJack", "nRF Sniffer", "2.4G Spectrum", "nRF Jammer"
};
static const char *const kNfcItems[] = {
    "NFC Reader", "MIFARE Dump", "MIFARE Clone",
    "NFC Emulator", "EMV Reader", "NTAG Editor"
};
static const char *const kIrItems[] = {
    "IR Remote", "IR Learn", "IR Replay", "IR Decoder"
};
static const char *const kUsbItems[] = {
    "BadUSB", "USB Mouse", "USB Storage"
};
static const char *const kSettingsItems[] = {
    "Flashlight", "SD", "Battery", "Clock", "About", "LEDs"
};

static const char *const kMainHint = "Wheel=select  OK=open  2s=off";
static const char *const kMenuHint = "Wheel=select  OK=open  Top=back";
static const char *const kAppHint = "Top=back";

static const MenuDef kMenus[MENU_COUNT] = {
    {"ABYSS", kMainItems, (int)(sizeof(kMainItems) / sizeof(kMainItems[0])), kMainHint},
    {"WiFi", kWifiItems, (int)(sizeof(kWifiItems) / sizeof(kWifiItems[0])), kMenuHint},
    {"BLE", kBleItems, (int)(sizeof(kBleItems) / sizeof(kBleItems[0])), kMenuHint},
    {"CC1101", kCc1101Items, (int)(sizeof(kCc1101Items) / sizeof(kCc1101Items[0])), kMenuHint},
    {"nRF24", kNrfItems, (int)(sizeof(kNrfItems) / sizeof(kNrfItems[0])), kMenuHint},
    {"NFC", kNfcItems, (int)(sizeof(kNfcItems) / sizeof(kNfcItems[0])), kMenuHint},
    {"IR", kIrItems, (int)(sizeof(kIrItems) / sizeof(kIrItems[0])), kMenuHint},
    {"USB", kUsbItems, (int)(sizeof(kUsbItems) / sizeof(kUsbItems[0])), kMenuHint},
    {"Settings", kSettingsItems, (int)(sizeof(kSettingsItems) / sizeof(kSettingsItems[0])), kMenuHint},
};

enum class UiState : uint8_t { MAIN, SUB, APP };

static UiState uiState = UiState::MAIN;
static UiState appReturnState = UiState::MAIN;
static MenuId currentMenu = MENU_MAIN;
static int menuCursor[MENU_COUNT] = {0};

static AppKind currentAppKind = APP_NONE;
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

static void drawCurrentMenu() {
    const MenuDef &m = kMenus[currentMenu];
    display.drawMenu(m.title, menuCursor[currentMenu], m.items, m.count, 2, m.hint);
}

static DeviceStatus currentStatus() {
    DeviceStatus st;
    st.sd = sdcard.mounted();
#if ARDUINO_USB_MODE
    st.usb = HWCDC::isPlugged();
#else
    st.usb = (bool)USB;
#endif
    st.charging = power.status().charging;
    st.battery = power.status().batteryPercent;
    return st;
}

static void refreshStatus() {
    power.update();
    display.setStatus(currentStatus());
}

// Builds the 3 text lines for the current app.
static void refreshApp(bool force) {
    char l1[64] = {0};
    char l2[64] = {0};
    char l3[64] = {0};

    if (currentAppKind == APP_FLASHLIGHT) {
        snprintf(l1, sizeof(l1), "On");
        snprintf(l2, sizeof(l2), "Top=back turns off");
    } else if (currentAppKind == APP_DIAG) {
        snprintf(l1, sizeof(l1), "Enc: %ld  Click: %lu",
                 (long)encoder.position(), (unsigned long)encoder.clickCount());
        snprintf(l2, sizeof(l2), "Top: %s  Heap: %uK",
                 userPressed ? "down" : "up", (unsigned)(ESP.getFreeHeap() / 1024));
        snprintf(l3, sizeof(l3), "Uptime: %lus", (unsigned long)(millis() / 1000));
    } else if (currentAppKind == APP_CLOCK) {
        const uint32_t s = millis() / 1000;
        snprintf(l1, sizeof(l1), "%02lu:%02lu:%02lu",
                 (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60),
                 (unsigned long)(s % 60));
        snprintf(l2, sizeof(l2), "Uptime since boot");
        snprintf(l3, sizeof(l3), "No RTC");
    } else if (currentAppKind == APP_ABOUT) {
        snprintf(l1, sizeof(l1), "ABYSS - Firmware %s", ABYSS_VERSION);
        snprintf(l2, sizeof(l2), "T-Embed CC1101 Plus");
        snprintf(l3, sizeof(l3), "ESP32-S3 16MB flash 8MB PSRAM");
    } else if (currentAppKind == APP_SD) {
        snprintf(l1, sizeof(l1), sdcard.mounted() ? "Card detected" : "No card");
        snprintf(l2, sizeof(l2), "Micro SD");
    } else if (currentAppKind == APP_BATTERY) {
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

static void enterApp(AppKind kind, const char *title) {
    currentAppKind = kind;
    currentAppTitle = title;
    appReturnState = uiState;
    uiState = UiState::APP;
    lastLine1[0] = lastLine2[0] = lastLine3[0] = 0;
    if (kind == APP_FLASHLIGHT) {
        leds.setAll(CRGB::White, 150);
    }
    lastAppUpdateMs = millis();
    if (kind == APP_BADUSB) {
        badUsb.start();
    } else if (kind == APP_WIFI_TOOL) {
        wifiTools.start(wifiToolId);
    } else {
        refreshApp(true);
    }
}

static void exitApp() {
    if (currentAppKind == APP_FLASHLIGHT) {
        leds.off();
    } else if (currentAppKind == APP_BADUSB) {
        badUsb.stop();
    } else if (currentAppKind == APP_WIFI_TOOL) {
        wifiTools.stop();
    }
    uiState = appReturnState;
    currentAppKind = APP_NONE;
    drawCurrentMenu();
}

static void goBack() {
    if (uiState == UiState::APP) {
        exitApp();
    } else if (uiState == UiState::SUB) {
        currentMenu = MENU_MAIN;
        uiState = UiState::MAIN;
        drawCurrentMenu();
    }
}

static void openSubmenu(MenuId id) {
    currentMenu = id;
    uiState = UiState::SUB;
    drawCurrentMenu();
}

static void openSelected() {
    const int idx = menuCursor[currentMenu];
    if (currentMenu == MENU_MAIN) {
        switch (idx) {
            case 0: openSubmenu(MENU_WIFI); break;
            case 1: openSubmenu(MENU_BLE); break;
            case 2: openSubmenu(MENU_CC1101); break;
            case 3: openSubmenu(MENU_NRF24); break;
            case 4: openSubmenu(MENU_NFC); break;
            case 5: openSubmenu(MENU_IR); break;
            case 6: openSubmenu(MENU_USB); break;
            case 7: enterApp(APP_DIAG, kMainItems[7]); break;
            case 8: openSubmenu(MENU_SETTINGS); break;
            default: break;
        }
    } else if (currentMenu == MENU_SETTINGS) {
        static const AppKind kSettingKinds[] = {
            APP_FLASHLIGHT, APP_SD, APP_BATTERY, APP_CLOCK, APP_ABOUT, APP_LEDS
        };
        enterApp(kSettingKinds[idx], kSettingsItems[idx]);
    } else if (currentMenu == MENU_WIFI) {
        static const uint8_t kTools[] = {
            WT_DEAUTHER, WT_EVIL_PORTAL, WT_BEACON, WT_PROBE,
            WT_PCAP, WT_CRACKER, WT_ANALYZER
        };
        if (idx >= 0 && idx < (int)(sizeof(kTools) / sizeof(kTools[0]))) {
            wifiToolId = kTools[idx];
            enterApp(APP_WIFI_TOOL, kMenus[MENU_WIFI].items[idx]);
        }
    } else if (currentMenu == MENU_USB && idx == 0) {
        enterApp(APP_BADUSB, kUsbItems[0]);
    } else {
        enterApp(APP_NONE, kMenus[currentMenu].items[idx]);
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
    badUsb.begin();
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
    drawCurrentMenu();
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
    if (delta != 0 && uiState != UiState::APP) {
        const int count = kMenus[currentMenu].count;
        int next = menuCursor[currentMenu] + delta;
        if (next < 0) next = 0;
        if (next > count - 1) next = count - 1;
        if (next != menuCursor[currentMenu]) {
            menuCursor[currentMenu] = next;
            display.setMenuCursor(next);
        }
    } else if (delta != 0 && uiState == UiState::APP) {
        if (currentAppKind == APP_BADUSB) badUsb.onRotate(delta);
        else if (currentAppKind == APP_WIFI_TOOL) wifiTools.onRotate(delta);
    }

    // --- Center click: open the selected entry / tool action
    const uint32_t clicks = encoder.clickCount();
    if (clicks != lastClickCount) {
        lastClickCount = clicks;
        if (uiState != UiState::APP) {
            openSelected();
        } else if (currentAppKind == APP_BADUSB) {
            badUsb.onSelect();
        } else if (currentAppKind == APP_WIFI_TOOL) {
            wifiTools.onSelect();
        }
    }

    // --- Tool apps update/render
    if (uiState == UiState::APP && currentAppKind == APP_BADUSB) {
        badUsb.update();
        if (badUsb.dirty()) badUsb.render();
    } else if (uiState == UiState::APP && currentAppKind == APP_WIFI_TOOL) {
        wifiTools.update();
        if (wifiTools.dirty()) wifiTools.render();
    }

    // --- Live app refresh (Clock, Diagnostics)
    if (uiState == UiState::APP &&
        (currentAppKind == APP_CLOCK || currentAppKind == APP_DIAG)) {
        const uint32_t period = (currentAppKind == APP_CLOCK) ? 1000 : APP_UPDATE_MS;
        if (now - lastAppUpdateMs >= period) {
            lastAppUpdateMs = now;
            refreshApp(false);
        }
    }

    // --- Battery / USB / SD status poll (1 s)
    if (now - lastStatusPollMs >= 1000) {
        lastStatusPollMs = now;
        refreshStatus();
        if (uiState == UiState::APP &&
            (currentAppKind == APP_BATTERY || currentAppKind == APP_SD)) {
            refreshApp(false);
        }
    }

    // --- Smooth menu animation frame (75 Hz target)
    display.updateMenuAnimation();

    // Let the IDLE task run (otherwise the watchdog reboots the board).
    delay(display.menuAnimating() ? 1 : 2);
}
