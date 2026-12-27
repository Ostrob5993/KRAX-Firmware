# ROOT - Firmware v0.13.0 (beta)

Simple firmware for the **LilyGO T-Embed CC1101 Plus** (ESP32-S3).
Work in progress: the current release is a minimal base, rebuilt from zero,
that only checks the essential hardware. Tools (WiFi, CC1101, NFC...) will be
added later, one at a time, each as a new beta version.

Version scheme: `v0.x.y` (beta). The patch number changes for small fixes,
the minor version (`v0.13.0` -> `v0.14.0`) for each published feature, then
a GitHub pre-release is published with the 4 `.bin` files.

## Current state (minimal base)

- **Power on / off**: the board wakes from deep sleep on a short press of the
  top button (GPIO 6). Hold that button 2 s -> `Powering off...` -> clean
  power off.
- **Display** ST7789 320x170: built-in font only, white text on black.
- **Wheel**: turns are counted on the screen (`Wheel`).
- **Center click**: clicks are counted on the screen (`Click`).
- **Top button**: short presses are counted on the screen (`Top`).
- **WS2812 LEDs**: turned off cleanly at boot.

The screen shows:

```
ROOT v0.13.0
Wheel: 0
Click: 0
Top: 0
Hold top 2 s = off
```

## Flash in one click

Open the web flasher in **Chrome or Edge (desktop)**:

**https://root-firmware.github.io/ROOT-Firmware/**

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
| `display.*` | ST7789 screen: backlight control, plain text lines |
| `power.*` | Power off (deep sleep), wake on the user button |
| `leds.*` | WS2813 x8 (FastLED) kept off |
| `encoder.*` | Wheel (quadrature in ISR) + center click |
| `main.cpp` | Boot, input counters, power off |
| `version.h` | Firmware version |
| `tools/make_manifest.py` | Builds the web flasher manifest |
| `tools/prefix_map.py` | Strips local user paths from firmware binaries |

## Project rules

- **Authorized targets only**: use this firmware and its tools only on systems
  you are allowed to test (your own lab, CTF platforms). Testing a system
  without its owner's permission is illegal.
- `AGENTS.md` (workspace root): hardware, pins, working method, autonomy.
- Never modify `../reference`. User backup lives in `../sauvegarde/`.
- One git commit after each working step.

## Roadmap (beta)

1. Test this base on the real board (screen, wheel, buttons, power off).
2. Rebuild the toolkit step by step, one app at a time: WiFi (scan, deauth,
   beacon spam, probe sniffer, PCAP capture, Evil Portal), then CC1101,
   nRF24, BLE, NFC, IR and BadUSB.
3. Planned hardware upgrade: ESP32-C5 dual-band 5 GHz module (UART).
