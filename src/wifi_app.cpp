#include "wifi_app.h"
#include <WiFi.h>

extern Display display;

static const char *MSG_EMPTY = "Aucun reseau";

void WifiApp::enter() {
    // Configuration WiFi (motif de reference/examples/test_wifi)
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.disconnect();
    startScan();
}

void WifiApp::leave() {
    WiFi.scanDelete();
    WiFi.mode(WIFI_OFF);
    _dirty = false;
}

void WifiApp::startScan() {
    _state = ST_SCANNING;
    _count = 0;
    _sel = 0;
    _top = 0;
    _scanStartMs = millis();
    _lastSec = 0xFFFFFFFF;
    _lastDots = 0xFF;
    WiFi.scanDelete();
    WiFi.scanNetworks(true); // asynchrone (non bloquant)
    _dirty = true;
}

void WifiApp::update() {
    if (_state == ST_SCANNING) {
        const uint32_t elapsedMs = millis() - _scanStartMs;
        const uint32_t sec = elapsedMs / 1000;
        const uint8_t dots = static_cast<uint8_t>((elapsedMs / 400) % 4);
        if (sec != _lastSec || dots != _lastDots) {
            _lastSec = sec;
            _lastDots = dots;
            _dirty = true;
        }

        const int result = WiFi.scanComplete();
        if (result == WIFI_SCAN_RUNNING) {
            return;
        }

        if (result == WIFI_SCAN_FAILED || result < 0) {
            WiFi.scanDelete();
            _state = ST_MESSAGE;
            _dirty = true;
            return;
        }

        // Recupere les reseaux dans notre tableau fixe
        int n = 0;
        for (int i = 0; i < result && n < MAX_NETS; i++) {
            formatSsid(WiFi.SSID(i), _nets[n].ssid, sizeof(_nets[n].ssid));
            _nets[n].rssi = WiFi.RSSI(i);
            n++;
        }
        WiFi.scanDelete();

        // Tri decroissant par RSSI (tri par insertion)
        for (int i = 1; i < n; i++) {
            WifiNetworkView key = _nets[i];
            int j = i - 1;
            while (j >= 0 && _nets[j].rssi < key.rssi) {
                _nets[j + 1] = _nets[j];
                j--;
            }
            _nets[j + 1] = key;
        }

        _count = n;
        _sel = 0;
        _top = 0;
        if (n > 0) {
            _state = ST_LIST;
            _dirty = true;
            Serial.printf("[WIFI] %d reseaux\n", n);
        } else {
            _state = ST_MESSAGE;
            _dirty = true;
            Serial.println("[WIFI] aucun reseau");
        }
    }
}

void WifiApp::onRotate(int32_t delta) {
    if (_state != ST_LIST || _count <= 0 || delta == 0) {
        return;
    }
    int sel = _sel + delta;
    if (sel < 0) sel = 0;
    if (sel > _count - 1) sel = _count - 1;
    if (sel == _sel) {
        return;
    }
    _sel = sel;
    if (_sel < _top) {
        _top = _sel;
    }
    if (_sel >= _top + WIFI_ROWS) {
        _top = _sel - WIFI_ROWS + 1;
    }
    if (_top > _count - WIFI_ROWS) {
        _top = _count > WIFI_ROWS ? _count - WIFI_ROWS : 0;
    }
    if (_top < 0) _top = 0;
    _dirty = true;
}

void WifiApp::onSelect() {
    if (_state == ST_SCANNING) {
        return;
    }
    startScan();
}

void WifiApp::render() {
    _dirty = false;
    if (_state == ST_SCANNING) {
        display.drawWifiScanning(_lastSec, _lastDots);
    } else if (_state == ST_LIST) {
        display.drawWifiList(_nets, _count, _sel, _top);
    } else {
        display.drawWifiMessage(MSG_EMPTY);
    }
}

void WifiApp::formatSsid(const String &src, char *dst, size_t dstSize) {
    // Filtre ASCII imprimable (les polices TFT_eSPI par defaut sont en ASCII)
    const size_t maxLen = dstSize - 1;
    size_t out = 0;
    for (size_t i = 0; i < src.length() && out < maxLen; i++) {
        char c = src[i];
        dst[out++] = (c >= 0x20 && c <= 0x7E) ? c : '?';
    }
    if (src.length() > maxLen && maxLen >= 2) {
        dst[maxLen - 2] = '.';
        dst[maxLen - 1] = '.';
        out = maxLen;
    }
    if (out == 0) {
        // SSID cache (vide)
        snprintf(dst, dstSize, "(cache)");
        return;
    }
    dst[out] = '\0';
}
