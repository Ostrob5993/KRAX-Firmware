#include "encoder.h"
#include "pins.h"

// Table de quadrature du factory (reference/examples/factory/factory.cpp)
static const int8_t kEncTable[4][4] = {
    { 0, -1,  1,  0},
    { 1,  0,  0, -1},
    {-1,  0,  0,  1},
    { 0,  1, -1,  0},
};

static const uint32_t DEBOUNCE_MS = 20;

volatile int32_t Encoder::sRaw = 0;
volatile uint8_t Encoder::sPrevAB = 0;

void IRAM_ATTR Encoder::isr() {
    const uint8_t a = digitalRead(BOARD_ENC_A);
    const uint8_t b = digitalRead(BOARD_ENC_B);
    const uint8_t cur = static_cast<uint8_t>((a << 1) | b);
    sRaw += kEncTable[sPrevAB][cur];
    sPrevAB = cur;
}

bool Encoder::begin() {
    pinMode(BOARD_ENC_A, INPUT_PULLUP);
    pinMode(BOARD_ENC_B, INPUT_PULLUP);
    pinMode(BOARD_ENC_KEY, INPUT_PULLUP);

    sRaw = 0;
    sPrevAB = static_cast<uint8_t>((digitalRead(BOARD_ENC_A) << 1) | digitalRead(BOARD_ENC_B));
    attachInterrupt(digitalPinToInterrupt(BOARD_ENC_A), isr, CHANGE);
    attachInterrupt(digitalPinToInterrupt(BOARD_ENC_B), isr, CHANGE);

    _clickRaw = (digitalRead(BOARD_ENC_KEY) == LOW);
    _clickPressed = _clickRaw;
    _clickLastChangeMs = millis();
    return true;
}

void Encoder::update() {
    // Anti-rebond du clic central
    const bool raw = (digitalRead(BOARD_ENC_KEY) == LOW);
    const uint32_t now = millis();
    if (raw != _clickPressed && (now - _clickLastChangeMs) >= DEBOUNCE_MS) {
        _clickLastChangeMs = now;
        _clickPressed = raw;
        if (raw) {
            _clickCount++;
        }
    }

    // Position en crans : 2 transitions = 1 cran (comme le factory)
    const int32_t d = sRaw / 2;
    if (d != _detents) {
        const int32_t delta = d - _detents;
        if (delta > 0) {
            _cw += static_cast<uint32_t>(delta);
            _lastDir = 1;
        } else {
            _ccw += static_cast<uint32_t>(-delta);
            _lastDir = -1;
        }
        _detents = d;
    }
}
