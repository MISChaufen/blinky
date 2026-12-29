// Data format of the fonts. A font covers ASCII 32..126 and the umlauts ÄÖÜäöüß.
#pragma once
#include <stdint.h>

namespace blinky {

constexpr int GLYPH_COUNT = 102;

struct Glyph {
  uint8_t  width;         // columns up to the next character, including the gap
  uint16_t columns[12];   // bit 0 = top row
};

struct Font {
  const Glyph* glyphs;    // GLYPH_COUNT entries, in the order of nextGlyph()
  int capTop;             // rows above the capital letters, used by umlauts
  int capHeight;          // rows of a capital letter
};

// Where a row or column of the font starts at a text size in percent. In between
// multiples of 100, some rows and columns get one LED more than others.
constexpr int scaled(int position, int percent) {
  int product = position * percent;
  return product >= 0 ? product / 100 : -((99 - product) / 100);   // rounds down
}

// Largest even text size (100, 200, ...) at which capital letters fit the height, at least 100.
constexpr int largestSize(const Font& font, int height) {
  int factor = height / font.capHeight;
  return factor > 1 ? factor * 100 : 100;
}

}  // namespace blinky
