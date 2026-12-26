#pragma once
#include <Arduino.h>
#include "display.h"

// WiFi app (beta): full 2.4 GHz WiFi toolkit.
// Tools: network scan, targeted deauth, deauth all, beacon spam,
// probe sniffer, WPA handshake capture (EAPOL M1/M2 + PMKID detection).
class WifiApp {
public:
    static const int MAX_NETS = 40;

    // Starts the app on its tools menu.
    void enter();
    // Leaves the app: stops everything and turns WiFi off.
    void leave();
    // Call from loop(): follows scan progress and runs attacks.
    void update();
    // Wheel: move the selection in menus/lists.
    void onRotate(int32_t delta);
    // Center click: open / run / stop.
    void onSelect();
    // Top button (short press). Returns true if the app should close.
    bool onBack();
    // Draws the current screen if needed (and clears dirty).
    void render();
    bool isDirty() const { return _dirty; }

private:
    enum State {
        ST_MENU,
        ST_SCANNING,
        ST_SCAN_LIST,
        ST_TARGET_MENU,
        ST_DEAUTH_TARGET,
        ST_CAPTURE,
        ST_CRACK,
        ST_DEAUTH_ALL,
        ST_AUTH_FLOOD,
        ST_BEACON,
        ST_SNIFFER
    };
    enum AfterScan { AFTER_LIST, AFTER_DEAUTH_ALL, AFTER_AUTH_FLOOD };

    void startScan(AfterScan after);
    void startDeauthTarget();
    void startCapture();
    void startCrack();
    void startDeauthAll();
    void startAuthFlood();
    void startBeacon();
    void startSniffer();
    void stopAttack();
    bool nextCandidate(char *out, size_t outSize);
    bool verifyCandidate(const char *pwd);

    static void promiscuousCb(void *buf, wifi_promiscuous_pkt_type_t type);
    static void formatSsid(const String &src, char *dst, size_t dstSize);

    State _state = ST_MENU;
    State _scanReturn = ST_MENU; // where to go back if a scan is cancelled
    AfterScan _afterScan = AFTER_LIST;
    int _menuSel = 0;
    int _targetSel = 0;

    WifiNetworkView _nets[MAX_NETS];
    int _count = 0;
    int _sel = 0;
    int _top = 0;
    uint32_t _scanStartMs = 0;
    uint32_t _lastSec = 0xFFFFFFFF;
    uint8_t _lastDots = 0xFF;

    // Attack / tool state
    int _targetIdx = 0;
    int _hopIdx = 0;
    uint8_t _chan = 1;
    uint32_t _pkts = 0;
    uint32_t _lastTxMs = 0;
    uint32_t _lastHopMs = 0;
    uint32_t _lastDrawMs = 0;
    uint8_t _beaconIdx = 0;
    uint16_t _beaconSeq = 0;

    // WPA cracker state
    uint8_t _crackPhase = 0; // 0 common list, 1 SSID-derived, 2 8 digits
    uint32_t _crackListIdx = 0;
    int _crackDerivedIdx = 0;
    int _crackDerivedCount = 0;
    uint32_t _crackNum = 0;
    uint32_t _crackTries = 0;
    uint32_t _crackStartMs = 0;
    uint32_t _crackLastDrawMs = 0;
    bool _crackFound = false;
    bool _capLogged = false;
    bool _crackHaveMaterial = false;
    bool _crackUsePmkid = false;
    char _crackCur[16] = "";
    char _crackFoundPwd[33] = "";
    char _crackDerived[20][33];

    bool _dirty = false;
};
