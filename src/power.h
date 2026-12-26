#pragma once
#define XPOWERS_CHIP_BQ25896
#include <XPowersLib.h>

// Module alimentation : chargeur/jauge BQ25896 en I2C et mise en veille.
class Power {
public:
    // Initialise l'I2C et le BQ25896. false si la puce ne repond pas.
    bool begin();
    // Extinction : peripheriques coupes, deep sleep, reveil par un appui
    // sur le bouton utilisateur (methode du factory). Ne rend jamais la main.
    void enterDeepSleep();

private:
    XPowersPPM ppm;
    bool ready = false;
};
