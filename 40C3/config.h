// All settings for hardware and display. Texts and images: content.h
#pragma once
#include <BlinkyLeds.h>

// ================== BRIGHTNESS + CURRENT ==================
constexpr uint8_t  BRIGHTNESS     = 14;     // 0..255 at startup. While running: "b 80" in the serial monitor
constexpr uint32_t MAX_CURRENT_MA = 10000;  // Estimated limit for all LEDs. Match it to your power supply!

// ================== PANELS ==================
// All modules are chained on one data line: left to right, then top to bottom.
constexpr blinky::MatrixConfig MATRIX = {
  .moduleWidth  = 22,
  .moduleHeight = 22,
  .modulesX     = 6,          // 6 x 484 = 2904 LEDs; 8 modules = 3872 LEDs
  .modulesY     = 1,
  .serpentine   = true,       // rows are wired in a zigzag
  .startBottom  = false,      // true: first LED of a module is at the bottom instead of the top
  .colorOrder   = {1, 0, 2},  // position of R, G, B in the signal. WS2812B: GRB = {1, 0, 2}
  .maxCurrentMa = MAX_CURRENT_MA,
};

// ================== SIGNAL ==================
constexpr int DATA_PIN = 33;
// true:  fast. 0 bits take only 0.9 µs, 1 bits 1.2 µs (limits of the WS2812B-V5).
// false: 1.25 µs per bit as in the old datasheet. Use it if LEDs flicker or show
//        wrong colors (older WS2812B, newer V6).
constexpr bool FAST_SIGNAL = true;

// ================== FONT ==================
// FONT_CLASSIC: 5x7 pixels, light      FONT_40C3: 10 pixels high, bold (Jersey 10, used by the 40C3)
constexpr const blinky::Font& FONT = blinky::FONT_40C3;
// Text size in percent. 100, 200, ... look cleanest; in between, some lines get one LED thicker.
// As large as possible: blinky::largestSize(FONT, MATRIX.height())
constexpr int TEXT_SIZE = 125;

// ================== DISPLAY ==================
constexpr int MAX_FPS      = 40;          // With many LEDs the data line is the limit (see README)
constexpr int SCROLL_SPEED = 40;          // Pixels per second, rounded to whole pixels per frame
constexpr int STARS        = 80;          // Twinkling stars behind text and images, 0 = off
constexpr int STAR_LEVEL   = 110;         // Brightest level of the stars, 0..255. Darker = looks further away
constexpr int STAR_GAP     = 3;           // Distance in pixels the stars keep to text and images

// ================== CHECKS (nothing to change below) ==================
constexpr blinky::SignalTiming TIMING = FAST_SIGNAL ? blinky::FAST_TIMING : blinky::CLASSIC_TIMING;

static_assert(blinky::isValid(MATRIX), "MATRIX is invalid or has more than 4000 LEDs");
static_assert(TEXT_SIZE >= 100 && blinky::scaled(FONT.capHeight, TEXT_SIZE) <= MATRIX.height(),
              "TEXT_SIZE is below 100 or does not fit the wall");
static_assert(MAX_FPS >= 1 && MAX_FPS <= 100, "MAX_FPS must be between 1 and 100");
static_assert(STARS >= 0 && STAR_GAP >= 0 && STAR_LEVEL >= 0 && STAR_LEVEL <= 255, "Invalid star settings");
