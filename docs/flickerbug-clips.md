# Playing flickerbug animations on the blinky wall

**Status: proposal, nothing is implemented yet.** Feedback is welcome, above all on the [questions for flickerbug](#questions-for-flickerbug).

## Situation

[blinky](../README.md) drives an LED wall with a small ESP32. It plays a fixed playlist of texts and images, with twinkling stars behind them. Images are drawn as rows of characters in the code, with eight colors and no movement of their own. Anything livelier, such as a dancing figure or a fire, would have to be programmed in C++ for this one wall, and there is no comfortable way to design it.

[flickerbug](https://github.com/faffeldt/flickerbug) solves exactly that part. It is an editor for LED animations written in Rust, with a live preview, and coding agents can work in it too. But its firmware is for the ESP32-C3, while the wall has a classic ESP32 and its own LED output, playlist and current limit.

So one project has the animations and the other has the wall, and nothing connects them yet.

## Goals

1. **Design in flickerbug, show on the wall.** An animation gets into the playlist with one command and one line of code.
2. **Mix freely.** Animations play between the existing texts and images, which stay as they are.
3. **Same picture.** The wall shows what flickerbug's preview shows, as far as its frame rate and brightness allow.
4. **Safe and steady.** The current limit also applies to animations, and they do not slow the wall down noticeably.
5. **Easy to build.** Building blinky still needs only the ESP32 core, not Rust or flickerbug.
6. **No burden for flickerbug.** It works with flickerbug as it is today. Changes there are optional.

Not goals: live streaming from a PC to the wall, changing animations without flashing, sound or interaction, and replacing blinky's own texts and images.

## Proposal

A tool on the PC records an animation as a **clip**, a compressed list of frames. The clip is compiled into the sketch and becomes one more item in `PLAYLIST`.

![Three frames of robot-party](flickerbug-robots.png)

*Three frames of flickerbug's `robot-party` (MIT), recorded with its panel changed from 160 × 24 to 132 × 22. This is a rendering, not a photo of the wall.*

## The wall

| | |
|---|---|
| LEDs | 132 × 22 = 2904 WS2812, all on one data line |
| Chip | classic ESP32 (Xtensa, not the C3), no PSRAM |
| Frame rate | about 15 FPS, one frame every 67 ms. The data line is the limit, not the CPU |
| Brightness | 14 of 255 by default, with an estimated current limit of 10 A |
| Free flash | about 990 KB in the app partition |

## Why recorded clips

| Way | Result |
|---|---|
| **Record frames from the WASM program** | **Proposed.** Exact colors of every LED, and the drawing cost does not matter on the chip |
| Run the Rust code on the ESP32 | Possible later, see [below](#later-running-the-rust-code-on-the-esp32) |
| ESP32-C3 firmware export | Different chip |
| Video export | GIF, MP4 and WebM change colors. MKV is lossless, but enlarged and has to be scaled down again |

## Specification

### Recording: `tools/flickerbug.py`

```bash
tools/flickerbug.py robot-party --seconds 12     # writes 40C3/clips/robot_party.h
```

It needs a running flickerbug, Node, Python and Pillow, and uses only what flickerbug already serves:

1. Get the compiled animation from `/api/animations/{name}/program`. Stop with the compiler's message if there is none.
2. Get `frames.js`, `program.js` and `console.js` from `/player/` and run them in Node, as flickerbug's own video export does.
3. Record `round(seconds * 1000 / frame time)` frames, spread evenly over the time. If `--seconds` is the length of the animation's loop, the clip has no visible seam.
4. Reduce all frames to one palette of up to 64 colors, without dithering, and compress them.
5. Write the header and print the size, the peak current and how many lit LEDs turn dark at the configured brightness.

The tool refuses `strips!`, panels larger than the wall, and a recording that had to start in the middle (flickerbug's `FRESH` message), because its state would be wrong.

The generated header names the animation, its revision, and the source and license to credit. It is committed, so building blinky needs neither Rust nor flickerbug.

### Clip format

A clip has a width, height, frame time, frame count, a palette of RGB colors and one byte stream. Each frame covers all pixels in rows from the top left. The top two bits of each byte say what follows:

| Byte | Meaning |
|---|---|
| `00nnnnnn` | keep the next n + 1 pixels from the previous frame |
| `01nnnnnn`, `00cccccc` | n + 1 pixels of color c |
| `10cccccc` | one pixel of color c |
| `11xxxxxx` | invalid |

A frame ends when all its pixels are covered. The first frame never keeps pixels, so a clip can start and loop at any time.

The decoder writes straight into `LedMatrix`, which still holds the previous frame. It therefore needs no frame buffer of its own. An invalid stream must never write outside the wall or read past the end of the data.

### Playing

```cpp
#include "clips/robot_party.h"

constexpr Item PLAYLIST[] = {
  text("Hello!", 0x00B4FF, 3),
  clip(ROBOT_PARTY, 12),        // clip, seconds; repeats if it is shorter
};
```

- `Clip` and its decoder go into `BlinkyLeds`, in plain C++ like the rest of the library.
- Clips smaller than the wall are centered.
- No stars are drawn during a clip. They would cover its dark areas, and the next frame builds on these pixels.
- The current limit applies to clips as to everything else.

## Measurements

Recorded with flickerbug [`47e8e44`](https://github.com/faffeldt/flickerbug/commit/47e8e44e63643e9cd7d7a548f944535e1ddd2dcf), with panels changed to 132 × 22, one frame every 67 ms, in the format above:

| Animation | Length | Size | Largest frame | Peak current at brightness 14 |
|---|---|---|---|---|
| `hello` | 12 s | 29 KB | 0.2 KB | 3.1 A |
| `robot-party` | 12 s (its loop) | 243 KB | 1.7 KB | 3.9 A |
| `rainbow-chaos` | 12 s | 290 KB | 2.4 KB | 7.6 A |
| `fire` | 4 s (its loop) | 111 KB | 2.1 KB | 5.7 A |

Uncompressed, 12 s take 1559 KB. Current is blinky's own estimate, not a measurement. A prototype decoder restored every frame exactly as it was after the palette step. **Nothing has been tested on the wall yet.**

## Known limits

- **Flash:** about 35 to 50 s of busy animation fit in total.
- **Motion:** the wall shows 15 FPS, flickerbug's preview 50. Fast motion looks choppier. flickerbug advances in steps of 20 ms, so 67 ms frames are also up to 20 ms off.
- **Dark colors:** at brightness 14, channel values below 18 of 255 are off and only 14 levels remain above that. Faint glow disappears.
- **Colors:** 64 per clip. Gradients can show bands.
- **Bright frames** take longer to send and can slow the wall down slightly.

## Plan

Each step is one pull request that leaves `main` working.

1. **Format and decoder.** `Clip` and its decoder in `BlinkyLeds`.
   *Done when* PC tests cover every kind of byte, looping, clips smaller than the wall, and damaged data under the address sanitizer.
2. **Recorder.** `tools/flickerbug.py`.
   *Done when* a recorded clip, decoded by the C++ code, equals the recorded frames after the palette step.
3. **Playlist.** `clip()`, no stars during clips, and a first clip based on `robot-party` with our own text. README, library README and preview updated.
   *Done when* all PC tests pass, the preview shows the clip and the sketch fits the flash.
4. **On the wall.** Check frame rate, colors, loop seam and heat, and adjust the brightness or the animation.
   *Done when* the clip runs for 30 minutes at the expected frame rate without flicker.

## Later: running the Rust code on the ESP32

`flickerbug`'s `board.rs` makes it easy to add a chip. As a test, `robot-party` was built for the classic ESP32 with a small board module that calls C functions, and linked into blinky. It added 16 KB of flash and 52 KB of RAM.

This would allow animations of any length. Open are the speed on the real chip, and that building blinky would need the Rust toolchain for Xtensa. It is not part of this plan.

## Questions for flickerbug

None of these block the plan.

1. **Interface:** are `/api/animations/{name}/program`, the files under `/player/` and the output of `frames.js` something we can build on, or do you expect them to change? We would pin a commit either way.
2. **Raw frames:** would an export of raw RGB frames, one pixel per LED at a chosen frame rate, fit into flickerbug? It would replace steps 1 to 3 of the recorder and avoid the 20 ms steps.
3. **Other chips:** would you be interested in a board module that calls C functions, so that animations can be linked into existing firmware? We could offer ours.
4. **Credit:** we would name flickerbug and its MIT license next to clips made from your examples. Is that fine for you?
