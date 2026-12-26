#pragma once
#include <Arduino.h>
#include <SD.h>
#include <DNSServer.h>
#include <WebServer.h>

enum WifiToolId : uint8_t {
    WT_DEAUTHER = 0,
    WT_EVIL_PORTAL,
    WT_BEACON,
    WT_PROBE,
    WT_PCAP,
    WT_CRACKER,
    WT_ANALYZER,
    WT_NONE = 0xFF
};

// WiFi offensive tools (Deauther, Evil Portal, Beacon Spam, Probe Sniff,
// PCAP Sniff, WiFi Analyzer). Compact text UI via Display::drawApp().
class WifiTools {
public:
    void start(uint8_t tool);
    void stop();
    void update();
    void onRotate(int32_t delta);
    void onSelect();
    bool dirty() const { return _dirty; }
    void render();

private:
    static const int MAX_NETS = 24;
    struct Net {
        char ssid[33];
        uint8_t bssid[6];
        uint8_t ch;
        int rssi;
    };

    uint8_t _tool = WT_NONE;
    bool _dirty = false;
    uint32_t _lastDrawMs = 0;
    uint32_t _lastTxMs = 0;
    uint32_t _lastHopMs = 0;
    uint32_t _pkts = 0;
    uint8_t _chan = 1;

    // Scan / list
    bool _scanning = false;
    Net _nets[MAX_NETS];
    int _netCount = 0;
    int _sel = 0;
    uint32_t _scanStartMs = 0;

    // Deauther
    bool _attack = false;

    // Beacon spam
    uint8_t _beaconIdx = 0;
    uint16_t _beaconSeq = 0;

    // PCAP capture
    File _pcap;
    bool _pcapOpen = false;
    uint32_t _eapolCount = 0;
    bool _hsM1 = false;
    bool _hsM2 = false;
    bool _pmkid = false;

    // Evil Portal
    DNSServer _dns;
    WebServer _server{80};
    uint32_t _portalCount = 0;

    void beginScan();
    void collectScan();
    void startAttack();
    void stopAttack();
    void startBeacon();
    void startProbe();
    void startPcap();
    void startPortal();
    void stopPortal();
    void portalRoot();
    void portalPost();
    void portalNotFound();
    const char *title() const;
};
