# BlinkyLeds

Arduino library for walls of chained WS2812 modules on a single GPIO of a classic ESP32.
It handles wiring, text and images, brightness, an estimated current limit and the LED signal.
It needs the ESP32 core 3.x and no other libraries.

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
  blinky::drawText(matrix, 0, 0, "Hello!", 3, blinky::RAINBOW);
  output.show(matrix, matrix.limitBrightness(22));
}
```

A complete sketch with error handling is in [`examples/Minimal`](examples/Minimal/Minimal.ino).

## Overview

| Header | Content |
|---|---|
| `LedMatrix.h` | `MatrixConfig` (module size, arrangement, wiring, color order, current limit) and `LedMatrix`, the pixel buffer |
| `Drawing.h` | `drawText`, `drawImage`, `textWidth`, `imageWidth`, `rainbow` |
| `Ws2812Timing.h` | `FAST_TIMING`, `CLASSIC_TIMING`, and `frameMs` for the possible frame time |
| `Ws2812Rmt.h` | `Ws2812Rmt`, sends frames in the background (ESP32 only) |

All of it is in the namespace `blinky`.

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
