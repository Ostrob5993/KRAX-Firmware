#pragma once
#define XPOWERS_CHIP_BQ25896
#include <XPowersLib.h>

// Module alimentation : chargeur/jauge BQ25896 en I2C.
// Extinction complete = coupure du chemin batterie (BATFET), methode
// de reference/examples/bq25896_shutdown.
class Power {
public:
    // Initialise l'I2C et le BQ25896. false si la puce ne repond pas.
    bool begin();
    // true si le BQ25896 est pret.
    bool isReady() const { return ready; }
    // true si l'alimentation vient de l'USB (extinction alors impossible).
    bool isUsbPowered();
    // Coupe le chemin batterie : extinction complete si sur batterie seule.
    void shutdown();
    // Extinction logicielle : peripheriques coupes, deep sleep, reveil par
    // un appui sur le bouton utilisateur (methode du factory). Ne rend jamais la main.
    void enterDeepSleep();

private:
    XPowersPPM ppm;
    bool ready = false;
};
