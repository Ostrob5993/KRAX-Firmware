#pragma once
#include <Arduino.h>

// Module encodeur rotatif : molette (A/B en interruption) + clic central.
// Methode du factory : table de quadrature en ISR IRAM_ATTR, anti-rebond 20 ms.
class Encoder {
public:
    // Configure les broches et les interruptions.
    bool begin();
    // A appeler dans loop() : anti-rebond du clic + comptage des crans.
    void update();

    // Position signee en crans (1 cran = 2 transitions).
    int32_t position() const { return _detents; }
    // Nombre de crans dans chaque direction.
    uint32_t countCW() const { return _cw; }
    uint32_t countCCW() const { return _ccw; }
    // Dernier sens observe : +1 horaire, -1 anti-horaire, 0 aucun.
    int8_t lastDirection() const { return _lastDir; }
    // Etat du clic central (appuye / relache) et nombre de clics.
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
