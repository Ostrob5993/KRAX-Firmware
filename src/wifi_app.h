#pragma once
#include <Arduino.h>
#include "display.h"

// Application WiFi (beta) : scan asynchrone des reseaux et liste navigable.
class WifiApp {
public:
    static const int MAX_NETS = 40;

    // Demarre l'application : mode STA + scan asynchrone.
    void enter();
    // Quitte l'application : arrete le scan et coupe le WiFi.
    void leave();
    // A appeler dans loop() : suit l'avancement du scan.
    void update();
    // Molette dans la liste : deplace la selection.
    void onRotate(int32_t delta);
    // Clic central : relance un scan.
    void onSelect();
    // Dessine l'ecran courant si besoin (et remet dirty a false).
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
