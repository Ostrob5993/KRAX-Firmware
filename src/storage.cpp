#include "storage.h"
#include <LittleFS.h>
#include <cstdarg>
#include <cstdio>

static const char *LOG_PATH = "/krax.log";
static const char *LOG_OLD = "/krax.old";
static const size_t LOG_MAX = 96 * 1024;

bool Storage::begin() {
    _ready = LittleFS.begin(true);
    if (_ready) {
        Serial.printf("[STORE] ready (%u/%u bytes used)\n",
                      (unsigned)LittleFS.usedBytes(), (unsigned)LittleFS.totalBytes());
    } else {
        Serial.println("[STORE] LittleFS mount failed");
    }
    return _ready;
}

void Storage::log(const char *fmt, ...) {
    if (!_ready) {
        return;
    }
    char msg[192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

    // Simple rotation: keep the previous file as /krax.old
    File f = LittleFS.open(LOG_PATH, "a");
    if (f && f.size() > LOG_MAX) {
        f.close();
        LittleFS.remove(LOG_OLD);
        LittleFS.rename(LOG_PATH, LOG_OLD);
        f = LittleFS.open(LOG_PATH, "a");
    }
    if (!f) {
        return;
    }
    f.printf("[%lus] %s\n", (unsigned long)(millis() / 1000), msg);
    f.close();
}
