# BlinkyLeds

Arduino library for walls of chained WS2812 modules on a single GPIO of a classic ESP32.
It handles wiring, text and images, brightness, an estimated current limit and the LED signal.
It needs the ESP32 core 3.x and no other libraries.

## Installation

Copy or link this folder into the `libraries` folder of your Arduino sketchbook, or pass its parent
folder to arduino-cli with `--libraries`.

## Example

```cpp
#include <BlinkyLeds.h>

blinky::LedMatrix matrix({.modulesX = 6, .maxCurrentMa = 10000});
blinky::Ws2812Rmt output;

void setup() {
  matrix.begin();                                 // false: invalid config or no memory
  output.begin(33, matrix, blinky::FAST_TIMING);  // returns an esp_err_t
}

void loop() {
  matrix.clear();
  blinky::drawText(matrix, 0, 0, "Hello!", blinky::FONT_CLASSIC, 300, blinky::RAINBOW);
  output.show(matrix, matrix.limitBrightness(22));
}
```

A complete sketch with error handling is in [`examples/Minimal`](examples/Minimal/Minimal.ino).

## Reference

`BlinkyLeds.h` includes everything. All names are in the namespace `blinky`.

### `MatrixConfig`

| Field | Default | Meaning |
|---|---|---|
| `moduleWidth`, `moduleHeight` | `22`, `22` | LEDs per module |
| `modulesX`, `modulesY` | `1`, `1` | Modules, chained left to right, then top to bottom |
| `serpentine` | `true` | Rows inside a module are wired in a zigzag |
| `startBottom` | `false` | `true` if the first LED of a module is at the bottom |
| `colorOrder` | `{1, 0, 2}` | Position of R, G, B in the signal, the default is GRB |
| `maxCurrentMa` | `2000` | Estimated current limit for all LEDs, in mA |

### `LedMatrix`: the pixel buffer

| Function | Purpose |
|---|---|
| `begin()` | Allocates the pixels. Call it once, before anything else. `false`: invalid config or no memory |
| `width()`, `height()`, `ledCount()` | Size of the wall |
| `clear()` | Switches all pixels off |
| `pixel(x, y)` | Pointer to the R, G, B bytes, `nullptr` outside the wall. 0, 0 is top left |
| `fillBlock(x, y, size, rgb)`, `fillRect(x, y, width, height, rgb)` | Paint a square or rectangle in the color `0xRRGGBB` |
| `estimateCurrentMa(brightness)` | Estimated current of the current picture |
| `limitBrightness(wanted)` | Brightness that stays within `maxCurrentMa` |
| `encode(out, brightness)`, `frameBytes()` | Data in sending order, for your own output |

### Drawing

| Function | Purpose |
|---|---|
| `drawText(matrix, x, y, text, font, percent, color, phase)` | UTF-8 text in `0xRRGGBB` or `RAINBOW`; `phase` moves the rainbow. `y` is the top of the capital letters |
| `drawImage(matrix, x, y, image, scale)` | Image made of strings, one character per pixel |
| `textWidth(text, font, percent)`, `imageWidth(image, scale)` | Width in pixels, for centering and scrolling |
| `textOverhang(text, font)` | Font rows a text needs above and below its capital letters |
| `rainbow(hue)` | Color wheel with 1536 steps |

Anything outside the wall is cut off, so scrolling only means changing `x`. Image colors are
`R` `G` `B` `Y` `C` `M` `O` `W`, everything else is off:

```cpp
constexpr const char* ROWS[] = {".R.", "RRR", ".R."};
constexpr blinky::Image PLUS = {ROWS, 3};
```

### Fonts

| Font | Capital letters | Overhang |
|---|---|---|
| `FONT_CLASSIC` | 7 rows, 5 columns | none |
| `FONT_40C3` | 10 rows, different widths | up to 3 rows above (Ä) and 2 below (g) |

Both know ASCII and the German umlauts, other characters appear as `?`.
Text sizes are in percent: 100 is one LED per pixel of the font, other sizes than multiples of 100 make
some lines one LED thicker. `largestSize(font, height)` returns the largest multiple of 100 that fits.

`FONT_40C3` is Jersey 10, the font of the 40th Chaos Communication Congress, from its
[style guide](https://events.ccc.de/congress/2026/infos/styleguide/). It is under the
[SIL Open Font License 1.1](src/Font40C3-LICENSE.txt), not under MIT: keep its license file when you
pass the library on.

To add another pixel font, convert it with `tools/convert_font.py` of the blinky repository and wrap
the result in a header like `Font40C3.h`.

### `Ws2812Rmt`: the output (ESP32 only)

| Function | Purpose |
|---|---|
| `begin(pin, matrix, timing)` | Sets up the output. Call it once, after `matrix.begin()` |
| `show(matrix, brightness)` | Sends the picture in the background |

Both return an `esp_err_t`, `ESP_OK` on success.

`timing` is `FAST_TIMING` or `CLASSIC_TIMING`. `frameMs(ledCount, timing, maxFps)` returns the time
to leave between two frames, for example 67 ms for 2904 LEDs with `FAST_TIMING`.

## Good to know

- **The current limit is up to you:** `show()` sends the brightness it is given. Pass it through
  `limitBrightness()` first. The limit is an estimate and does not replace a fuse.
- **Check settings at compile time** with `static_assert(blinky::isValid(config))`. At most 4000 LEDs.
- **Timing:** `FAST_TIMING` is about 30 % faster, but at the limits of the WS2812B-V5. Use
  `CLASSIC_TIMING` if LEDs flicker or show wrong colors.
- **`show()` blocks only while the previous frame is still being sent.** You can draw again as
  soon as it returns.
- **One output per ESP32:** it uses all RMT memory. Other chips (S2, S3, C3) have less and are not supported.
- **Memory:** 9 bytes of heap per LED, about 26 KB for 2904 LEDs.
