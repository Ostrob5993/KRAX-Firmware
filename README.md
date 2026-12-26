# KRAX - Firmware

Personal beta firmware for the LilyGO T-Embed CC1101 Plus (ESP32-S3),
built step by step. The official repository is cloned in `../reference`
(read-only).

## Current state (beta)

- **Power on / off**: short press on the top button (GPIO 6) wakes the device
  from deep sleep; hold 2 s = clean power off with no text on screen.
- **Display** ST7789: backlight held LOW during boot (no red flash on wake),
  UI in rotation 3.
- **WS2812 LEDs** x8 properly turned off at boot.
- **Controls**: wheel (A/B in interrupt) = navigate, center click = select/OK,
  top button = back (long press = power off).
- **Main menu** + **WiFi** app (beta toolkit, not yet tested on hardware):
  - Network scan (SSID / channel / RSSI, scrollable)
  - Deauth: targeted (per network) or All (channel hopping over all found APs)
  - Auth flood: forged authentication requests with random MACs over all
    found APs (client table exhaustion, channel hopping)
  - Beacon spam (12 fake SSIDs, channel hopping)
  - Probe sniffer (unique devices seen via probe requests, MAC display)
  - Capture WPA: forged deauth + EAPOL sniffing (M1 / M2 / PMKID detection)
  - Crack WPA: offline check with PBKDF2-HMAC-SHA1 + PRF-512 using the
    captured handshake or PMKID (common list, SSID-derived, 8-digit numeric)
- **Auto-log (always on)**: every scan (AP list), usable WPA capture and found
  password is appended automatically to `/krax.log` on internal flash
  (LittleFS, 3.5 MB partition, rotates to `/krax.old` past 96 KB). No SD card
  or user action needed.
- Last known good on hardware: controls test screen (commit db07cc8).

## Flash in one click

Open the web flasher in **Chrome or Edge (desktop)**:

**https://Ostrob5993.github.io/KRAX-Firmware/**

Plug the T-Embed CC1101 Plus over USB-C, click **Connect & Flash**, pick the
serial port, then **Install**. The page flashes bootloader, partitions and app.

Manual download: [krax-firmware.bin](https://github.com/Ostrob5993/KRAX-Firmware/releases/download/beta/krax-firmware.bin)
(merged image, flash at `0x0`) or [firmware.bin](https://github.com/Ostrob5993/KRAX-Firmware/releases/download/beta/firmware.bin) (app, flash at `0x10000`).

## Build / flash

```
cd firmware
pio run                                    # build
pio run -t upload --upload-port COM3       # flash (adjust port)
```

Last known port: COM3. Monitor: `pio device monitor -p COM3 -b 115200 -d firmware`.

## Source layout (`src/`)

| File | Role |
|---|---|
| `pins.h` | All pin definitions (no hardcoded pins elsewhere) |
| `display.*` | ST7789 screen: menu, WiFi screens, input test |
| `power.*` | BQ25896 (I2C), deep sleep, wake on button |
| `leds.*` | WS2813 x8 (FastLED) |
| `encoder.*` | Wheel (quadrature in ISR) + center click |
| `wifi_app.*` | WiFi app: async scan, scrollable list |
| `main.cpp` | Boot, Menu / WiFi state machine, power off |

## Project rules

- `AGENTS.md` (workspace root): hardware, pins, working method, autonomy.
- Never modify `../reference`. User backup lives in `../sauvegarde/`.
- One git commit after each working step.

## Roadmap (beta)

1. WiFi: WPA capture (deauth + handshake/PMKID), offline cracking.
2. Apps: CC1101, nRF24, IR, NFC, SD, audio, battery.
3. Multi-app menu (WiFi is the first app).

## Planned hardware upgrades

- **5 GHz module**: **ESP32-C5-WIFI6-KIT-N32R8-UM** (~27 EUR)
  - ESP32-C5 dual-band 2.4 + 5 GHz (Wi-Fi 6), 8 MB PSRAM, 32 MB flash
  - U.FL/IPEX connector + SMA pigtail + included whip antenna
  - planned use: remote 5 GHz WiFi radio linked over UART
    (TX/RX/GND + 3V3); the ESP32-S3 keeps screen, menu and encoder
  - power: 3.3 V regulator able to handle peaks (~400 mA) + decoupling cap
- **Antennas**: dual-band 2.4/5 GHz 8-9 dBi SMA for the C5; per-radio antennas
  for the T-Embed (2 x Taoglas GW.34.5153 2.4 GHz + adapters, Taoglas TI.18.3113
  868 MHz, 433 MHz antenna for CC1101); check SMA vs RP-SMA, use short RG316
  U.FL pigtails.
