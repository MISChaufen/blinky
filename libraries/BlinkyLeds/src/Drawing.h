// Text, pixel images and colors for a LedMatrix.
#pragma once
#include <stdint.h>
#include "Font.h"
#include "LedMatrix.h"

namespace blinky {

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

// Text sizes are in percent: 100 = one LED per pixel of the font.
int textWidth(const char* utf8, const Font& font, int percent);
int imageWidth(const Image& image, int scale);

// How many rows a text needs above and below its capital letters, in rows of the font.
// Depends on the characters used, for example above for "Ä" and below for "g".
struct Overhang { int above, below; };
Overhang textOverhang(const char* utf8, const Font& font);

// x, y is the top left corner of the capital letters and may be outside the wall.
// color is 0xRRGGBB or RAINBOW; phase shifts the rainbow.
// Knows ASCII and German umlauts, prints others as '?'.
void drawText(LedMatrix& matrix, int x, int y, const char* utf8, const Font& font, int percent, uint32_t color,
              uint32_t phase = 0);
void drawImage(LedMatrix& matrix, int x, int y, const Image& image, int scale);

// Reads one UTF-8 character, advances the pointer and returns its index in Font::glyphs.
int nextGlyph(const char*& utf8);

}  // namespace blinky
