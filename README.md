# Firmware T-Embed CC1101 Plus — versions beta

Firmware personnel pour le LilyGO T-Embed CC1101 Plus (ESP32-S3), construit
etape par etape. Le depot officiel est clone dans `../reference` (lecture seule).

## Etat actuel (beta)

- **Allumer / eteindre** : appui simple sur le bouton haut (GPIO 6) = reveil
  (deep sleep) ; appui maintenu 2 s = extinction propre sans texte.
- **Ecran** ST7789 : retroeclairage verrouille LOW pendant le boot (aucun
  residu rouge), interface en rotation 3.
- **LED WS2812** x8 eteintes proprement.
- **Commandes** : molette (A/B en interruption) = naviguer, clic central =
  valider, bouton haut = retour (appui long = extinction).
- **Menu principal** + application **WiFi** (scan asynchrone, liste triee par
  signal, rescan). En cours de test.
- Dernier etat valide sur carte : ecran de test des commandes (commit db07cc8).

## Compiler / flasher

```
cd firmware
pio run                                    # compiler
pio run -t upload --upload-port COM3       # flasher (adapter le port)
```

Dernier port utilise : COM3. Moniteur : `pio device monitor -p COM3 -b 115200 -d firmware`.

## Organisation du code (`src/`)

| Fichier | Role |
|---|---|
| `pins.h` | Toutes les broches (aucune broche en dur ailleurs) |
| `display.*` | Ecran ST7789, menu, ecran WiFi, ecran de test |
| `power.*` | BQ25896 (I2C), deep sleep, reveil par bouton |
| `leds.*` | WS2813 x8 (FastLED) |
| `encoder.*` | Molette (quadrature en ISR) + clic central |
| `wifi_app.*` | Application WiFi : scan asynchrone, liste navigable |
| `main.cpp` | Demarrage, machine a etats Menu / WiFi, extinction |

## Regles du projet

- AGENTS.md (racine du projet) : materiel, broches, methode de travail, autonomie.
- Ne jamais modifier `../reference`. Sauvegarde utilisateur dans `../sauvegarde/`.
- Un commit git apres chaque etape qui fonctionne.

## A venir (roadmap beta)

1. WiFi : capture WPA (deauth + handshake/PMKID), cassage hors ligne.
2. Applications : CC1101, nRF24, IR, NFC, SD, audio, batterie.
3. Menu multi-applications (WiFi etant la premiere application).

## Materiel prevu (upgrade futur)

- **Module 5 GHz** : kit AliExpress **ESP32-C5-WIFI6-KIT-N32R8-UM** (~27 EUR)
  - ESP32-C5 bi-bande 2,4 + 5 GHz (Wi-Fi 6), 8 Mo PSRAM, 32 Mo flash
  - connecteur U.FL/IPEX + pigtail SMA + antenne fouet fournie
  - usage prevu : radio Wi-Fi 5 GHz deportee, reliee en UART (TX/RX/GND + 3V3)
    a l'ESP32-S3 ; l'ESP32-S3 garde l'ecran, le menu et l'encodeur
  - alimentation : prevoir regulateur 3,3 V capable des pointes (~400 mA) + capa
- **Antennes** : antenne bi-bande 2,4/5 GHz 8-9 dBi SMA (remplace le fouet fourni),
  antennes par radio (nRF24 2,4 GHz, CC1101 433/868/915 MHz selon usage),
  verifier SMA vs RP-SMA et utiliser du pigtail U.FL RG316 court.
