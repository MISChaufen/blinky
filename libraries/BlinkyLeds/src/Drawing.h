// Text, pixel images and colors for a LedMatrix.
#pragma once
#include <stdint.h>
#include "LedMatrix.h"

namespace blinky {

constexpr int GLYPH_HEIGHT = 7;             // font is 5x7 pixels, times the scale
constexpr uint32_t RAINBOW = 0xFF000000;    // special text color, not a real one

// An image is a list of strings, one character per pixel (see paletteColor).
struct Image {
  const char* const* rows;
  int rowCount;
};

// Color wheel with 1536 steps, returns 0xRRGGBB.
uint32_t rainbow(uint32_t hue);
// R red, G green, B blue, Y yellow, C cyan, M magenta, O orange, W white, others off.
uint32_t paletteColor(char c);

int textWidth(const char* utf8, int scale);
int imageWidth(const Image& image, int scale);

// x, y is the top left corner and may be outside the wall. color is 0xRRGGBB or
// RAINBOW; phase shifts the rainbow. Knows ASCII and German umlauts, prints others as '?'.
void drawText(LedMatrix& matrix, int x, int y, const char* utf8, int scale, uint32_t color, uint32_t phase = 0);
void drawImage(LedMatrix& matrix, int x, int y, const Image& image, int scale);

// Reads one UTF-8 character, advances the pointer and returns its index in FONT.
int nextGlyph(const char*& utf8);

}  // namespace blinky
