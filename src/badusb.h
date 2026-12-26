#pragma once
#include <Arduino.h>
#include <SD.h>

// BadUSB: USB HID keyboard running DuckyScript-style commands from SD
// (/badusb.txt) or a built-in demo script when no file is present.
class BadUsb {
public:
    // Registers the HID keyboard interface (call once in setup).
    void begin();
    // Enters the app (screen ready, waits for OK to run).
    void start();
    // Leaves the app: releases keys and closes the script file.
    void stop();
    // Non-blocking script runner, call from loop().
    void update();
    // Center click: run the script.
    void onSelect();
    void onRotate(int32_t delta) { (void)delta; }
    bool dirty() const { return _dirty; }
    void render();

private:
    enum State : uint8_t { READY, RUNNING, DONE };
    State _state = READY;
    bool _dirty = true;
    bool _fromFile = false;
    int _demoIdx = 0;
    File _file;
    uint32_t _waitUntil = 0;
    char _lastCmd[48] = "";

    bool openScript();
    void closeScript();
    bool nextLine(char *out, size_t outSize);
    void handleLine(char *line);
};
