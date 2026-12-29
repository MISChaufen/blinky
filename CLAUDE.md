# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Scrolling text and pixel images on a WS2812 LED wall (6 chained modules of 22 × 22 = 2904 LEDs), driven by a classic ESP32 (D1 Mini ESP32, no PSRAM) on **GPIO 33**. Everything is in English: code, comments, serial output and docs.

## Commands

Run from the repository root. Needs ESP32 core 3.x (built with 3.3.5), no external libraries.

```bash
# All PC tests (g++ only) / only tests whose name contains "star"
tests/run.sh
tests/run.sh star

# Build only
arduino-cli compile -b esp32:esp32:d1_mini32 --warnings all --libraries libraries 08_D1Mini_1GPIO

# Build and flash
arduino-cli compile -u -b esp32:esp32:d1_mini32:UploadSpeed=460800 -p /dev/ttyUSB0 --libraries libraries 08_D1Mini_1GPIO

# Render docs/preview.gif again after changing content or look (needs ffmpeg and Pillow)
tools/preview.py
```

On the serial monitor (115200 baud), `?` prints FPS, estimated current and free heap; `b 0..255` sets the brightness until reboot.

## Architecture

- `libraries/BlinkyLeds`: reusable LED control, knows nothing about playlists. `LedMatrix` (pixels, wiring map, brightness, current limit), `Drawing` (text, images), `Ws2812Timing` (pulse lengths, frame time), `Ws2812Rmt` (hardware output).
- `08_D1Mini_1GPIO`: the tool on top. `config.h` has all settings, `content.h` the images and `PLAYLIST`, `show.*` plays it and draws the stars, the `.ino` does frame pacing and serial commands.

Frame flow: `Show::nextFrame()` draws into `LedMatrix` → `limitBrightness()` → `Ws2812Rmt::show()` encodes into one of two buffers, waits for the previous transfer and sends in the background.

Things that are easy to break:

- Everything except `Ws2812Rmt` and the `.ino` must stay plain C++ without Arduino or ESP-IDF headers, because the PC tests compile it. `Ws2812Rmt` is tested against the fake driver in `tests/stubs`; extend the stubs when using more of the RMT API. The real signal can only be checked on hardware.
- The pixel buffer is in LED chain order. Always go through `LedMatrix::pixel(x, y)`.
- Frame time follows from LED count and bit timing (`frameMs()`), and the scroll step from the frame time. The data line limits the wall to about 15 FPS, not the CPU. The test `every_frame_is_sent_in_time` can fail with brighter settings or content.
- Stars are drawn after the content, but only where nothing is lit within `STAR_GAP`; a test enforces that they never change text or images.
- The current limit is an estimate (20 mA per color channel, 1 mA idle per LED), and `Ws2812Rmt::show()` does not apply it: call `limitBrightness()` first.

## Documentation

Three files repeat facts from the code, update them together with it:

- `README.md`: settings and defaults from `config.h`, serial commands, frame rates
- `libraries/BlinkyLeds/README.md`: public API of the library, defaults of `MatrixConfig`
- `docs/preview.gif`: rendered from `PLAYLIST`

## Git

Changes go to `main` through pull requests on https://github.com/MISChaufen/blinky. Local-only files are listed in `.git/info/exclude`; do not add or publish them.
