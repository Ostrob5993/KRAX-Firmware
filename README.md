# KRAX - Firmware

Beta firmware for the LilyGO T-Embed CC1101 Plus (ESP32-S3), kept simple:
step by step, one feature at a time. Official repo cloned in `../reference`
(read-only).

## Current state (minimal base)

- **Power on / off**: short press on the top button (GPIO 6) wakes the device
  from deep sleep; hold 2 s = clean power off (no text on screen).
- **Display** ST7789: backlight latched LOW during boot (no flash on wake).
- **Controls**: wheel (A/B in interrupt) = navigate, center click = OK,
  top button = back (long press = power off).
- **Main menu**: minimal skeleton (single placeholder entry, no apps yet).
- **WS2812 LEDs**: turned off cleanly at boot.

## Flash in one click

Open the web flasher in **Chrome or Edge (desktop)**:

**https://Ostrob5993.github.io/KRAX-Firmware/**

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
| `display.*` | ST7789 screen: backlight control, main menu |
| `power.*` | BQ25896 (I2C), deep sleep, wake on button |
| `leds.*` | WS2813 x8 (FastLED) kept off |
| `encoder.*` | Wheel (quadrature in ISR) + center click |
| `main.cpp` | Boot, menu navigation, power off |

## Project rules

- `AGENTS.md` (workspace root): hardware, pins, working method, autonomy.
- Never modify `../reference`. User backup lives in `../sauvegarde/`.
- One git commit after each working step.

## Roadmap (beta)

1. Add apps one by one in the main menu (WiFi first, then CC1101, nRF24, IR,
   NFC, SD, audio, battery).
2. Planned hardware upgrade: ESP32-C5 dual-band 5 GHz module (UART).
