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
- 🔤 **Two fonts**, including Jersey 10, the font of the 40C3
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

`tools/preview.py` renders the playlist to `docs/preview.gif` and the fonts to `docs/fonts.png` (needs g++, ffmpeg and Pillow).

## Fonts

![The same text in both fonts: FONT_CLASSIC above, FONT_40C3 below](docs/fonts.png)

Choose the font for all texts in [`config.h`](08_D1Mini_1GPIO/config.h):

```cpp
constexpr const blinky::Font& FONT = blinky::FONT_40C3;   // or blinky::FONT_CLASSIC
```

| Font | Look |
|---|---|
| `FONT_CLASSIC` | 5 × 7 pixels, light, all characters equally wide |
| `FONT_40C3` (default) | [Jersey 10](https://events.ccc.de/congress/2026/infos/styleguide/) from the official 40C3 style guide: bold, capitals 10 pixels high |

`TEXT_SIZE` sets the text size in percent, 100 is one LED per pixel of the font. Multiples of 100 look
cleanest; in between, some lines get one LED thicker. On 22 rows, `FONT_40C3` fits up to 220 and
`FONT_CLASSIC` up to 328. `blinky::largestSize(FONT, MATRIX.height())` picks the largest multiple of 100.

A single text can also have its own font and size:

```cpp
text("Model:Citizen", RAINBOW, 5, blinky::FONT_CLASSIC, 300),
```

On 22 rows, `FONT_40C3` at size 200 loses one row of LEDs at the top and bottom in words with
letters like "g" or "p". Texts that are much too tall, such as "Äpfel", are shown at size 100.

## Settings

All settings are in [`config.h`](08_D1Mini_1GPIO/config.h). Invalid values stop the build with an
explanation.

| Setting | Default | Meaning |
|---|---|---|
| `BRIGHTNESS` | `14` | Brightness at startup, 0 to 255 |
| `MAX_CURRENT_MA` | `10000` | Estimated current limit for all LEDs, in mA |
| `.moduleWidth`, `.moduleHeight` | `22`, `22` | LEDs per module |
| `.modulesX`, `.modulesY` | `6`, `1` | Arrangement of the modules, at most 4000 LEDs in total |
| `.serpentine` | `true` | Rows inside a module are wired in a zigzag |
| `.startBottom` | `false` | `true` if the first LED of a module is at the bottom |
| `.colorOrder` | `{1, 0, 2}` | Position of R, G, B in the signal, the default is GRB |
| `DATA_PIN` | `33` | GPIO of the data line |
| `FAST_SIGNAL` | `true` | Shorter pulses for a higher frame rate, see below |
| `MAX_FPS` | `40` | Upper limit, only reached with few LEDs |
| `SCROLL_SPEED` | `40` | Scrolling speed in pixels per second |
| `FONT` | `FONT_40C3` | Font for all texts, see [Fonts](#fonts) |
| `TEXT_SIZE` | `125` | Text size in percent, see [Fonts](#fonts) |
| `STARS` | `80` | Number of stars, `0` = off |
| `STAR_LEVEL` | `110` | Highest brightness of a star, 0 to 255 |
| `STAR_GAP` | `3` | Distance in pixels the stars keep to text and images |

### While running

Open the serial monitor with `arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200`:

| Command | Effect |
|---|---|
| `b 30` | Sets the brightness (0 to 255) until the next restart |
| `?` | Shows frame rate, brightness, estimated current and free memory |

## Frame rate

The data line is the bottleneck, not the ESP32:

| `FAST_SIGNAL` | 2904 LEDs | 4000 LEDs |
|---|---|---|
| `true` (default, for WS2812B-V5) | about 15 FPS | about 11 FPS |
| `false` (timing of the old datasheet) | about 11 FPS | about 8 FPS |

## Troubleshooting

| Problem | Try this |
|---|---|
| Nothing lights up, or only a single LED | Check that `DATA_PIN` matches the wiring and that the ground is shared |
| Flickering or random colors | Set `FAST_SIGNAL` to `false`, add a level shifter |
| Red and green are swapped | Change `.colorOrder`, for example to `{0, 1, 2}` for RGB |
| Every second row is mirrored | Change `.serpentine` |
| The picture is upside down | Change `.startBottom` |
| Darker than `BRIGHTNESS` | The current limit is active: `?` shows the set and the shown brightness |
| The on-board LED blinks | Startup or output failed, the serial monitor shows the reason |
| `BlinkyLeds.h: No such file` | Build with `--libraries libraries` |

## Using the library in your own project

[BlinkyLeds](libraries/BlinkyLeds) works without the rest of this repository. Copy or link the
folder `libraries/BlinkyLeds` into the `libraries` folder of your Arduino sketchbook and start with
the example under *File → Examples → BlinkyLeds → Minimal*. Its
[README](libraries/BlinkyLeds/README.md) has the full guide.

## Project structure

| Folder | Content |
|---|---|
| [`08_D1Mini_1GPIO`](08_D1Mini_1GPIO) | The sketch: settings, playlist, stars, serial commands |
| [`libraries/BlinkyLeds`](libraries/BlinkyLeds) | The LED library: wiring, drawing, brightness, current limit, RMT output |
| [`tests`](tests) | Tests that run on a PC |
| [`tools`](tools) | Preview generator and font converter |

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

Except for the font Jersey 10 in [`Font40C3.h`](libraries/BlinkyLeds/src/Font40C3.h):
© 2023 The Soft Type Project Authors, under the
[SIL Open Font License 1.1](libraries/BlinkyLeds/src/Font40C3-LICENSE.txt).
