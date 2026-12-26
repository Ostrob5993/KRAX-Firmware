#pragma once
#include <Arduino.h>

// Rotary encoder module: wheel (A/B in interrupt) + center click.
// Factory method: quadrature table in an IRAM_ATTR ISR, 20 ms debounce.
class Encoder {
public:
    // Configures the pins and interrupts.
    bool begin();
    // Call from loop(): click debounce + detent counting.
    void update();

    // Signed position in detents (1 detent = 2 transitions).
    int32_t position() const { return _detents; }
    // Number of detents in each direction.
    uint32_t countCW() const { return _cw; }
    uint32_t countCCW() const { return _ccw; }
    // Last direction seen: +1 clockwise, -1 counter-clockwise, 0 none.
    int8_t lastDirection() const { return _lastDir; }
    // Center click state (pressed / released) and click count.
    bool clickPressed() const { return _clickPressed; }
    uint32_t clickCount() const { return _clickCount; }

private:
    static void IRAM_ATTR isr();
    static volatile int32_t sRaw;
    static volatile uint8_t sPrevAB;

    int32_t _detents = 0;
    uint32_t _cw = 0;
    uint32_t _ccw = 0;
    int8_t _lastDir = 0;

    bool _clickPressed = false;
    bool _clickRaw = false;
    uint32_t _clickLastChangeMs = 0;
    uint32_t _clickCount = 0;
};
