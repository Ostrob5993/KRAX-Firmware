#pragma once
#include <Arduino.h>
#include "display.h"

// WiFi app (beta): asynchronous network scan and scrollable list.
class WifiApp {
public:
    static const int MAX_NETS = 40;

    // Starts the app: STA mode + asynchronous scan.
    void enter();
    // Leaves the app: stops the scan and turns WiFi off.
    void leave();
    // Call from loop(): follows scan progress.
    void update();
    // Wheel in the list: moves the selection.
    void onRotate(int32_t delta);
    // Center click: restarts a scan.
    void onSelect();
    // Draws the current screen if needed (and sets dirty back to false).
    void render();
    bool isDirty() const { return _dirty; }

private:
    enum State { ST_SCANNING, ST_LIST, ST_MESSAGE };

    void startScan();
    static void formatSsid(const String &src, char *dst, size_t dstSize);

    State _state = ST_MESSAGE;
    WifiNetworkView _nets[MAX_NETS];
    int _count = 0;
    int _sel = 0;
    int _top = 0;
    uint32_t _scanStartMs = 0;
    uint32_t _lastSec = 0xFFFFFFFF;
    uint8_t _lastDots = 0xFF;
    bool _dirty = false;
};
