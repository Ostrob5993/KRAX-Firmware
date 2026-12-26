# ABYSS - Firmware v0.7.0 (beta)

Beta firmware for the LilyGO T-Embed CC1101 Plus (ESP32-S3), kept simple:
step by step, one feature at a time. Official repo cloned in `../reference`
(read-only).

Version scheme: `v0.x.y` beta (`src/version.h` is the source of truth). Bump
the minor version (`v0.7.0` -> `v0.8.0`) for each published feature/fix, then
tag `vX.Y.Z` and publish the GitHub release with the 4 `.bin` assets.

## Current state (minimal base)

- **Power on / off**: `Powering on...` at boot, then main menu; hold the top
  button (GPIO 6) 2 s -> `Powering off...` -> clean power off; short press
  wakes the device from deep sleep.
- **Display** ST7789: backlight latched LOW during boot (no flash on wake).
- **Font**: Inter (OFL) anti-aliased smooth font, 3 sizes embedded in flash
  (14 px hints, 18 px menu, 32 px power messages).
- **Header status**: `SD` / `USB` labels shown only when detected (USB =
  PC host only, not a charger), plus 4 battery bars (25 / 50 / 75 / 100 %),
  green while charging.
- **Smooth menu**: blue selection box slides between items with smoothstep
  easing, partial redraws at a 75 Hz target cadence (13.3 ms/frame).
- **Controls**: wheel (A/B in interrupt) = navigate, center click = OK,
  top button = back (long press = power off).
- **Main menu** (2 columns): WiFi, BLE, CC1101, nRF24, NFC, IR, USB,
  Diagnostics, Settings.
- **Submenus** (2 columns each):
  - WiFi: Deauther, Evil Portal, Beacon Spam, Probe Sniff, PCAP Sniff,
    WPA Cracker, WiFi Analyzer
  - BLE: BLE Scanner, BLE Spam, BadBT, BLE Logger
  - CC1101: Capture, Replay, Freq Analyzer, Jammer, Brute Force
  - nRF24: MouseJack, nRF Sniffer, 2.4G Spectrum, nRF Jammer
  - NFC: NFC Reader, MIFARE Dump, MIFARE Clone, NFC Emulator, EMV Reader,
    NTAG Editor
  - IR: IR Remote, IR Learn, IR Replay, IR Decoder
  - USB: BadUSB, USB Mouse, USB Storage
  - Settings: Flashlight, SD, Battery, Clock, About, LEDs
- **BadUSB** (USB → BadUSB): TinyUSB HID keyboard (USB mode OTG), runs
  DuckyScript commands from `/badusb.txt` on SD (or a built-in demo script).
- **WiFi tools**: Deauther (scan + select AP + deauth), Evil Portal (captive
  portal, captures password to `/abyss_portal.txt` on SD), Beacon Spam,
  Probe Sniff, PCAP Sniff (`/abyss_wifi.pcap` on SD, handshake/PMKID flags),
  WiFi Analyzer. WPA Cracker is still a placeholder.
- **Apps**: Flashlight (LEDs on/off), Clock (uptime), Diagnostics (live
  encoder/button/heap), About, SD (card status) and Battery (%/charge) are
  active; the other tools show "No tool yet".
- **WS2812 LEDs**: turned off cleanly at boot.

## Preview

| Main menu | Settings |
|:---:|:---:|
| ![Main menu](screenshots/main-menu.png) | ![Settings](screenshots/settings.png) |
| **WiFi** | **CC1101** |
| ![WiFi](screenshots/wifi.png) | ![CC1101](screenshots/cc1101.png) |
| **About** | **Diagnostics** |
| ![About](screenshots/about.png) | ![Diagnostics](screenshots/diagnostics.png) |

## Flash in one click

Open the web flasher in **Chrome or Edge (desktop)**:

**https://abyss-firmware.github.io/ABYSS-Firmware/**

Plug the T-Embed CC1101 Plus over USB-C, click **Connect & Flash**, pick the
serial port, then **Install**.

## Build / flash

```
cd firmware
pio run                                    # build
pio run -t upload --upload-port COM3       # flash (adjust port)
```

Monitor: `pio device monitor -p COM3 -b 115200 -d firmware`.

## Source layout (`src/`)

| File | Role |
|---|---|
| `pins.h` | All pin definitions (no hardcoded pins elsewhere) |
| `display.*` | ST7789 screen: backlight control, smooth font, main menu |
| `fonts/` | Inter VLW headers (14/18/32 px) + `OFL.txt` license |
| `power.*` | BQ25896 + BQ27220 (I2C), battery status, deep sleep |
| `sdcard.*` | Micro SD mount/detection on shared SPI |
| `leds.*` | WS2813 x8 (FastLED) kept off |
| `encoder.*` | Wheel (quadrature in ISR) + center click |
| `main.cpp` | Boot, menu navigation, power off |
| `tools/make_vlw_font.py` | Regenerates `src/fonts/*.h` (TTF -> VLW C array) |
| `tools/prefix_map.py` | Strips local user paths from firmware binaries |

## Project rules

- `AGENTS.md` (workspace root): hardware, pins, working method, autonomy.
- Never modify `../reference`. User backup lives in `../sauvegarde/`.
- One git commit after each working step.

## Roadmap (beta)

1. Add apps one by one in the main menu (WiFi first, then CC1101, nRF24, IR,
   NFC, SD, battery).
2. Planned hardware upgrade: ESP32-C5 dual-band 5 GHz module (UART).





