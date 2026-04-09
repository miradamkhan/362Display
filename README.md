# 362Display

Minimal RP2350 + Pico SDK display bring-up for an ILI9341 (MSP2202) TFT.

## What it does
- Initializes SPI + ILI9341 in landscape mode (`320x240`)
- Runs a quick color test (`red`, `green`, `blue`, `black`)
- Draws a static menu screen:
  - `GAME MENU`
  - `FLAPPY BIRD`
  - `TETRIS`
  - `SETTINGS`
- Blinks debug LED on `GPIO17` so firmware activity is visible even if the LCD is white

## Build/Upload (PlatformIO)
```bash
pio run
pio run -t upload
pio device monitor -b 115200
```
