<div align="center">

# ✨ blinky

**Blinkenlights for the virtual hackerspace [MISChaufen](https://mischaufen.de)**

Scrolling text, pixel images and twinkling stars on 2904 LEDs,
driven by a single GPIO of an ESP32.

![Board](https://img.shields.io/badge/board-D1_Mini_ESP32-E7352C?logo=espressif&logoColor=white)
![LEDs](https://img.shields.io/badge/LEDs-up_to_4000-00B4FF)
![Dependencies](https://img.shields.io/badge/external_libraries-none-60C060)
[![License: MIT](https://img.shields.io/badge/license-MIT-FFC040)](LICENSE)

![Preview of the LED wall: rainbow scrolling text, heart, space invader and smiley in front of twinkling stars](docs/preview.gif)

<sub>Rendered on a PC with the sketch's own drawing code</sub>

</div>

## Features

- 🌈 **Texts** with umlauts, in one color or as a rainbow
- 👾 **Images**, drawn as character grids right in the source code
- ⭐ **Stars** in the background that never get in the way of text and images
- 🔆 **Brightness** adjustable, even while running
- 🔌 **Current limit** that dims the wall when needed
- ⚡ **Signal from the RMT hardware** of the ESP32, no bit-banging
- 📦 **Reusable library** for your own LED projects: [BlinkyLeds](libraries/BlinkyLeds)

## Quick start

You need [arduino-cli](https://arduino.github.io/arduino-cli/) and the ESP32 core 3.x (tested with 3.3.5):

```bash
arduino-cli core install esp32:esp32
arduino-cli compile -u -b esp32:esp32:d1_mini32:UploadSpeed=460800 -p /dev/ttyUSB0 \
  --libraries libraries 08_D1Mini_1GPIO
```

In the Arduino IDE: set this folder as the sketchbook location (*File → Preferences*) so that it
finds the library, open `08_D1Mini_1GPIO`, and select the board **WEMOS D1 MINI ESP32**.

> [!WARNING]
> Before switching on, set `MAX_CURRENT_MA` in `config.h` to match your power supply.
> The current limit is based on an estimate and does not replace a fuse.

## Wiring

```mermaid
flowchart LR
  PSU["5 V power supply<br>with fuse"]
  ESP["D1 Mini ESP32"]
  LS["Level shifter<br>74AHCT125"]
  M1["Module 1<br>22 × 22"]
  M2["Module 2"]
  M6["Module 6"]
  ESP -- "GPIO 33" --> LS -- "470 Ω" --> M1 --> M2 -. "…" .-> M6
  PSU == "5 V + GND to every module" ==> M1
  PSU -- "GND" --- ESP
```

- **Modules:** 6 WS2812 panels of 22 × 22 LEDs, chained left to right, rows in a zigzag
- **Power:** feed 5 V and ground into every module, never through the ESP32 or USB.
  Add 1000 µF at the 5 V input of the first LED.
- **Ground:** the ESP32 and the power supply need a common ground.
- **Level shifter:** recommended, because the ESP32 only outputs 3.3 V

## Your own texts and images

Everything is in [`content.h`](08_D1Mini_1GPIO/content.h). One character is one pixel:

```cpp
constexpr const char* HEART[] = {
  ".RR.RR.",
  "RRRRRRR",
  "RRRRRRR",
  ".RRRRR.",
  "..RRR..",
  "...R...",
};

constexpr Item PLAYLIST[] = {
  text("Model:Citizen from MiSChaufen", RAINBOW),
  image(HEART, 3, 3),             // scale, seconds
  text("Hello!", 0x00B4FF, 3),    // color, seconds
};
```

Colors: `R` red, `G` green, `B` blue, `Y` yellow, `C` cyan, `M` magenta, `O` orange, `W` white,
`.` off. Anything too wide for the wall scrolls through.

`tools/preview.py` renders the playlist to `docs/preview.gif` (needs g++, ffmpeg and Pillow).

## Settings

The most important values in [`config.h`](08_D1Mini_1GPIO/config.h):

| Setting | Default | Meaning |
|---|---|---|
| `BRIGHTNESS` | `22` | Brightness at startup, 0 to 255 |
| `MAX_CURRENT_MA` | `10000` | Estimated current limit for all LEDs |
| `DATA_PIN` | `33` | GPIO of the data line |
| `.modulesX`, `.modulesY` | `6`, `1` | Arrangement of the modules |
| `.serpentine`, `.startBottom` | `true`, `false` | Wiring inside the modules |
| `SCROLL_SPEED` | `40` | Scrolling speed in pixels per second |
| `STARS` | `30` | Number of stars, `0` = off |
| `STAR_LEVEL`, `STAR_GAP` | `110`, `3` | Brightness of the stars and distance to text and images |

**While running**, in the serial monitor (115200 baud): `b 30` sets the brightness until the next
restart, `?` shows frame rate, estimated current and free memory.

## Frame rate

The data line is the bottleneck, not the ESP32:

| `FAST_SIGNAL` | 2904 LEDs | 4000 LEDs |
|---|---|---|
| `true` (default, for WS2812B-V5) | about 15 FPS | about 11 FPS |
| `false` (timing of the old datasheet) | about 11 FPS | about 8 FPS |

If the LEDs flicker or show wrong colors, set `FAST_SIGNAL` to `false`.

## Project structure

| Folder | Content |
|---|---|
| [`08_D1Mini_1GPIO`](08_D1Mini_1GPIO) | The sketch: settings, playlist, stars, serial commands |
| [`libraries/BlinkyLeds`](libraries/BlinkyLeds) | The LED library: wiring, drawing, brightness, current limit, RMT output |
| [`tests`](tests) | Tests that run on a PC |
| [`tools`](tools) | Preview generator |

## Tests

They need only `g++`, no hardware:

```bash
tests/run.sh         # all
tests/run.sh star    # only tests with "star" in their name
```

They cover the wiring map, drawing, brightness, current limit, timing and the whole playlist. The
RMT output is tested against a fake driver, so the real signal still has to be checked on the wall.

## License

[MIT](LICENSE) © 2026 Benjamin Boortz
