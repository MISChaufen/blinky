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

// Largest scale at which capital letters fit the height, at least 1.
constexpr int largestScale(const Font& font, int height) {
  int scale = height / font.capHeight;
  return scale > 1 ? scale : 1;
}

}  // namespace blinky
