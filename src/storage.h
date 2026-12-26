#pragma once
#include <Arduino.h>

// Auto-log storage on internal flash (LittleFS, "spiffs" partition).
// Everything worth keeping is appended to /krax.log automatically.
class Storage {
public:
    // Mounts LittleFS (formats the partition on first use if needed).
    bool begin();
    // Appends a timestamped line to /krax.log (rotates past 96 KB).
    void log(const char *fmt, ...);
    bool isReady() const { return _ready; }

private:
    bool _ready = false;
};
