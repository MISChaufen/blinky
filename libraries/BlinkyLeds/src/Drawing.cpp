#include "Drawing.h"
#include <string.h>

namespace blinky {

uint32_t rainbow(uint32_t hue) {   // 6 sections of 256 steps
  hue %= 1536;
  uint32_t up = hue & 0xFF, down = 255 - up;
  switch (hue >> 8) {
    case 0:  return 0xFF0000 | up << 8;
    case 1:  return down << 16 | 0x00FF00;
    case 2:  return 0x00FF00 | up;
    case 3:  return down << 8 | 0x0000FF;
    case 4:  return up << 16 | 0x0000FF;
    default: return 0xFF0000 | down;
  }
}

uint32_t paletteColor(char c) {
  switch (c) {
    case 'R': return 0xFF0000;
    case 'G': return 0x00FF00;
    case 'B': return 0x0000FF;
    case 'Y': return 0xFFFF00;
    case 'C': return 0x00FFFF;
    case 'M': return 0xFF00FF;
    case 'O': return 0xFF6000;
    case 'W': return 0xFFFFFF;
    default:  return 0;
  }
}

int nextGlyph(const char*& p) {
  uint8_t c = *p++;
  if (c >= 32 && c <= 126) return c - 32;
  uint32_t code = c >= 0xF0 ? c & 0x07 : c >= 0xE0 ? c & 0x0F : c & 0x1F;
  while ((*p & 0xC0) == 0x80) code = code << 6 | (*p++ & 0x3F);
  if (c < 0xC0) return '?' - 32;
  switch (code) {
    case 0xC4: return 95;    // Ä
    case 0xD6: return 96;    // Ö
    case 0xDC: return 97;    // Ü
    case 0xE4: return 98;    // ä
    case 0xF6: return 99;    // ö
    case 0xFC: return 100;   // ü
    case 0xDF: return 101;   // ß
    case 0x2013: case 0x2014: return '-' - 32;                // dashes
    case 0x201C: case 0x201D: case 0x201E: return '"' - 32;   // quotation marks
    case 0x2018: case 0x2019: return '\'' - 32;               // apostrophes
    default: return '?' - 32;
  }
}

int textWidth(const char* s, const Font& font, int percent) {
  int width = 0, gap = 0;   // the gap after the last character does not count
  while (*s) {
    const Glyph& glyph = font.glyphs[nextGlyph(s)];
    width += scaled(glyph.width, percent);
    gap = glyph.columns[glyph.width - 1] ? 0 : scaled(glyph.width, percent) - scaled(glyph.width - 1, percent);
  }
  return width - gap;
}

Overhang textOverhang(const char* s, const Font& font) {
  Overhang result = {0, 0};
  while (*s) {
    const Glyph& glyph = font.glyphs[nextGlyph(s)];
    for (int col = 0; col < glyph.width; col++)
      for (int bit = 0; bit < 16; bit++)
        if (glyph.columns[col] >> bit & 1) {
          int row = bit - font.capTop;
          if (-row > result.above) result.above = -row;
          if (row - font.capHeight + 1 > result.below) result.below = row - font.capHeight + 1;
        }
  }
  return result;
}

int imageWidth(const Image& image, int scale) {
  int w = 0;
  for (int r = 0; r < image.rowCount; r++) {
    int len = strlen(image.rows[r]);
    if (len > w) w = len;
  }
  return w * scale;
}

void drawText(LedMatrix& matrix, int x, int y, const char* s, const Font& font, int percent, uint32_t color,
              uint32_t phase) {
  while (*s && x < matrix.width()) {
    const Glyph& glyph = font.glyphs[nextGlyph(s)];
    for (int col = 0; col < glyph.width; col++) {
      int left = x + scaled(col, percent), right = x + scaled(col + 1, percent);
      if (right <= 0 || left >= matrix.width()) continue;
      uint32_t rgb = color == RAINBOW ? rainbow((left + (percent + 99) / 100) * 12 + phase) : color;
      for (int bit = 0; bit < 16; bit++)
        if (glyph.columns[col] >> bit & 1) {
          int top = scaled(bit - font.capTop, percent), bottom = scaled(bit - font.capTop + 1, percent);
          matrix.fillRect(left, y + top, right - left, bottom - top, rgb);
        }
    }
    x += scaled(glyph.width, percent);
  }
}

void drawImage(LedMatrix& matrix, int x, int y, const Image& image, int scale) {
  for (int r = 0; r < image.rowCount; r++)
    for (int c = 0; image.rows[r][c]; c++)
      if (uint32_t rgb = paletteColor(image.rows[r][c]))
        matrix.fillBlock(x + c * scale, y + r * scale, scale, rgb);
}

}  // namespace blinky
