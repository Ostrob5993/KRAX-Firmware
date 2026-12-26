#include "badusb.h"
#include "display.h"
#include <SD.h>
#include <cctype>
#include <cstring>
#include <cstdio>
#include "USB.h"
#include "USBHIDKeyboard.h"

extern Display display;
USBHIDKeyboard Keyboard;

static const char *const kDemoScript[] = {
    "REM ABYSS BadUSB demo",
    "DELAY 400",
    "GUI r",
    "DELAY 700",
    "STRING notepad",
    "ENTER",
    "DELAY 600",
    "STRING ABYSS BadUSB ready",
    "ENTER",
    nullptr
};

static int namedKey(const char *s) {
    if (strcasecmp(s, "ENTER") == 0) return KEY_RETURN;
    if (strcasecmp(s, "TAB") == 0) return KEY_TAB;
    if (strcasecmp(s, "ESC") == 0 || strcasecmp(s, "ESCAPE") == 0) return KEY_ESC;
    if (strcasecmp(s, "SPACE") == 0) return ' ';
    if (strcasecmp(s, "BACKSPACE") == 0) return KEY_BACKSPACE;
    if (strcasecmp(s, "DELETE") == 0) return KEY_DELETE;
    if (strcasecmp(s, "INSERT") == 0) return KEY_INSERT;
    if (strcasecmp(s, "HOME") == 0) return KEY_HOME;
    if (strcasecmp(s, "END") == 0) return KEY_END;
    if (strcasecmp(s, "CAPSLOCK") == 0) return KEY_CAPS_LOCK;
    if (strcasecmp(s, "UP") == 0) return KEY_UP_ARROW;
    if (strcasecmp(s, "DOWN") == 0) return KEY_DOWN_ARROW;
    if (strcasecmp(s, "LEFT") == 0) return KEY_LEFT_ARROW;
    if (strcasecmp(s, "RIGHT") == 0) return KEY_RIGHT_ARROW;
    if (strcasecmp(s, "F1") == 0) return KEY_F1;
    if (strcasecmp(s, "F2") == 0) return KEY_F2;
    if (strcasecmp(s, "F3") == 0) return KEY_F3;
    if (strcasecmp(s, "F4") == 0) return KEY_F4;
    if (strcasecmp(s, "F5") == 0) return KEY_F5;
    if (strcasecmp(s, "F6") == 0) return KEY_F6;
    if (strcasecmp(s, "F7") == 0) return KEY_F7;
    if (strcasecmp(s, "F8") == 0) return KEY_F8;
    if (strcasecmp(s, "F9") == 0) return KEY_F9;
    if (strcasecmp(s, "F10") == 0) return KEY_F10;
    if (strcasecmp(s, "F11") == 0) return KEY_F11;
    if (strcasecmp(s, "F12") == 0) return KEY_F12;
    return 0;
}

static int modifierKey(const char *s) {
    if (strcasecmp(s, "GUI") == 0 || strcasecmp(s, "WINDOWS") == 0) return KEY_LEFT_GUI;
    if (strcasecmp(s, "CTRL") == 0 || strcasecmp(s, "CONTROL") == 0) return KEY_LEFT_CTRL;
    if (strcasecmp(s, "ALT") == 0) return KEY_LEFT_ALT;
    if (strcasecmp(s, "SHIFT") == 0) return KEY_LEFT_SHIFT;
    return 0;
}

void BadUsb::begin() {
    Keyboard.begin();
    USB.begin();
}

void BadUsb::closeScript() {
    if (_file) _file.close();
    _fromFile = false;
}

bool BadUsb::openScript() {
    closeScript();
    if (SD.exists("/badusb.txt")) {
        _file = SD.open("/badusb.txt", FILE_READ);
        if (_file) {
            _fromFile = true;
            return true;
        }
    }
    _demoIdx = 0;
    _fromFile = false;
    return false;
}

bool BadUsb::nextLine(char *out, size_t outSize) {
    out[0] = '\0';
    if (_fromFile) {
        if (!_file || !_file.available()) return false;
        size_t n = 0;
        while (_file.available()) {
            int c = _file.read();
            if (c < 0) break;
            if (c == '\n') break;
            if (c == '\r') continue;
            if (n + 1 < outSize) out[n++] = (char)c;
        }
        out[n] = '\0';
        return n > 0 || _file.available();
    }
    const char *line = kDemoScript[_demoIdx];
    if (!line) return false;
    snprintf(out, outSize, "%s", line);
    _demoIdx++;
    return true;
}

void BadUsb::start() {
    closeScript();
    _state = READY;
    _dirty = true;
    _lastCmd[0] = '\0';
    render();
}

void BadUsb::stop() {
    Keyboard.releaseAll();
    closeScript();
    _state = READY;
    _dirty = false;
}

void BadUsb::onSelect() {
    if (_state == RUNNING) return;
    const bool file = openScript();
    _state = RUNNING;
    _waitUntil = millis() + 150;
    snprintf(_lastCmd, sizeof(_lastCmd), "%s", file ? "SD script" : "demo script");
    _dirty = true;
}

void BadUsb::handleLine(char *line) {
    // Trim leading spaces.
    char *s = line;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '\0') return;
    snprintf(_lastCmd, sizeof(_lastCmd), "%.38s", s);
    _dirty = true;

    // REM / comment
    if (strncasecmp(s, "REM", 3) == 0 && (s[3] == ' ' || s[3] == '\0')) return;
    if (s[0] == '#' || (s[0] == '/' && s[1] == '/')) return;

    // DELAY n
    if (strncasecmp(s, "DELAY", 5) == 0 && (s[5] == ' ' || s[5] == '\t')) {
        unsigned long ms = strtoul(s + 6, nullptr, 10);
        if (ms > 5000) ms = 5000;
        _waitUntil = millis() + ms;
        return;
    }

    // STRING text
    if (strncasecmp(s, "STRING", 6) == 0 && (s[6] == ' ' || s[6] == '\t')) {
        Keyboard.print(s + 7);
        _waitUntil = millis() + 60;
        return;
    }

    // Modifier combos: GUI r, CTRL c, ALT TAB, SHIFT F5...
    char *sp = strchr(s, ' ');
    if (sp) {
        *sp = '\0';
        char *arg = sp + 1;
        while (*arg == ' ' || *arg == '\t') arg++;
        const int mod = modifierKey(s);
        if (mod) {
            int key = 0;
            if (arg[0] && arg[1] == '\0') key = (uint8_t)arg[0];
            else key = namedKey(arg);
            if (key) {
                Keyboard.press(mod);
                Keyboard.press((uint8_t)key);
                delay(15);
                Keyboard.releaseAll();
            }
            _waitUntil = millis() + 60;
            return;
        }
    }

    // Single named key.
    const int key = namedKey(s);
    if (key) {
        Keyboard.press((uint8_t)key);
        delay(15);
        Keyboard.release((uint8_t)key);
        _waitUntil = millis() + 40;
        return;
    }

    // Single character line: type it.
    if (s[0] && !s[1]) {
        Keyboard.press((uint8_t)s[0]);
        delay(10);
        Keyboard.release((uint8_t)s[0]);
        _waitUntil = millis() + 30;
    }
}

void BadUsb::update() {
    if (_state != RUNNING) return;
    if ((int32_t)(millis() - _waitUntil) < 0) return;

    char line[128];
    if (!nextLine(line, sizeof(line))) {
        Keyboard.releaseAll();
        closeScript();
        _state = DONE;
        snprintf(_lastCmd, sizeof(_lastCmd), "Done");
        _dirty = true;
        return;
    }
    if (line[0] == '\0') return;
    handleLine(line);
}

void BadUsb::render() {
    const char *l1 = "OK = run";
    if (_state == RUNNING) l1 = "Running...";
    else if (_state == DONE) l1 = "Done";
    const char *l2 = _fromFile ? "Script: /badusb.txt" : "Script: demo";
    if (_state == READY) l2 = SD.exists("/badusb.txt") ? "Script: /badusb.txt" : "Script: demo";
    const char *l3 = _lastCmd[0] ? _lastCmd : "(DuckyScript)";
    display.drawApp("BadUSB", l1, l2, l3, "OK=run  Top=back");
    _dirty = false;
}
