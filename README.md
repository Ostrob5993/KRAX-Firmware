# ROOT - Firmware v0.12.0 (beta)

Offensive firmware for the LilyGO T-Embed CC1101 Plus (ESP32-S3), kept simple:
step by step, one feature at a time. Official repo cloned in `../reference`
(read-only).

Version scheme: `v0.x.y` beta (`src/version.h` is the source of truth). Bump
the minor version (`v0.10.0` -> `v0.11.0`) for each published feature/fix, then
tag `vX.Y.Z` and publish the GitHub release with the 4 `.bin` assets.

## Current state (minimal base)

- **Theme "ROOT" (black and white)**: black background, white text, white
  selection box with black text, white footer bar. No grey, no
  anti-aliasing: every screen is composed in RAM from 1-bit bitmaps and
  pushed to the panel pixel for pixel, so all edges stay sharp. The two
  colours live in `src/theme.h`.
- **Logo**: the dragon, stored as a 1-bit bitmap (`src/logo/dragon.h`), shown
  on the power-on screen.

- **Power on / off**: `Powering on...` at boot, then main menu; hold the top
  button (GPIO 6) 2 s -> `Powering off...` -> clean power off; short press
  wakes the device from deep sleep.
- **Display** ST7789: backlight latched LOW during boot (no flash on wake).
- **Font**: Inter (OFL), weight 500, rasterised without anti-aliasing into
  a 1-bit bitmap font (`src/fonts/pixel_16.h`, about 1.3 KB).
- **Header status**: `SD` / `USB` labels shown only when detected (USB =
  PC host only, not a charger), plus 4 battery bars (25 / 50 / 75 / 100 %),
  with a lightning bolt while charging.
- **Smooth menu**: white selection box slides between items with smoothstep
  easing, partial redraws at a 75 Hz target cadence (13.3 ms/frame).
- **Controls**: wheel (A/B in interrupt) = navigate, center click = OK,
  top button = back (long press = power off).
- **Menu**: single placeholder entry `WiFi` (opens a `No tool yet` screen).
  All other apps were removed for a clean, reliable base.
- **WS2812 LEDs**: turned off cleanly at boot.

## Preview

| Main menu | Powering on |
|:---:|:---:|
| ![Main menu](screenshots/main-menu.png) | ![Powering on](screenshots/powering-on.png) |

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
| `theme.h` | The two theme colours (black and white) |
| `display.*` | ST7789 screen: frame buffers, bitmap text, header status, menu |
| `fonts/` | 1-bit bitmap font + `OFL.txt` license |
| `logo/` | Dragon logo as a 1-bit bitmap |
| `power.*` | BQ25896 + BQ27220 (I2C), battery status, deep sleep |
| `sdcard.*` | Micro SD mount/detection on shared SPI |
| `leds.*` | WS2813 x8 (FastLED) kept off |
| `encoder.*` | Wheel (quadrature in ISR) + center click |
| `main.cpp` | Boot, menu navigation, power off |
| `tools/make_pixel_font.py` | Builds `src/fonts/pixel_16.h` (TTF -> 1-bit bitmaps) |
| `tools/make_bitmap.py` | Builds a 1-bit bitmap header from an image |
| `tools/render_screens.py` | Renders the screenshots on the PC from the generated data |
| `tools/prefix_map.py` | Strips local user paths from firmware binaries |

## Project rules

- **Authorized targets only**: use this firmware and its tools only on systems
  you are allowed to test (your own lab, CTF platforms). Testing a system
  without its owner's permission is illegal.
- `AGENTS.md` (workspace root): hardware, pins, working method, autonomy.
- Never modify `../reference`. User backup lives in `../sauvegarde/`.
- One git commit after each working step.

## Roadmap (beta)

1. Test this base on the real board (screen, wheel, buttons, battery, SD).
2. Rebuild the toolkit step by step, one app at a time: WiFi (scan, deauth,
   beacon spam, probe sniffer, PCAP capture, Evil Portal), then CC1101,
   nRF24, BLE, NFC, IR and BadUSB.
3. Planned hardware upgrade: ESP32-C5 dual-band 5 GHz module (UART).
