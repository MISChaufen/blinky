// Wiring, drawing, brightness, current limit and timing of the BlinkyLeds library.
#include <BlinkyLeds.h>
#include <algorithm>
#include <set>
#include <string>
#include "check.h"

using namespace blinky;

static void fillWhite(LedMatrix& m) {
  for (int y = 0; y < m.height(); y++)
    for (int x = 0; x < m.width(); x++) m.fillBlock(x, y, 1, 0xFFFFFF);
}
static std::vector<uint8_t> encoded(const LedMatrix& m, uint8_t brightness = 255) {
  std::vector<uint8_t> out(m.frameBytes());
  m.encode(out.data(), brightness);
  return out;
}
// Position in the LED chain of a pixel, as seen in the data that is sent
static int ledAt(LedMatrix& m, int x, int y) {
  m.clear();
  m.fillBlock(x, y, 1, 0xFFFFFF);
  std::vector<uint8_t> out = encoded(m);
  int found = -1;
  for (size_t i = 0; i < out.size(); i++)
    if (out[i]) { CHECK(found < 0 || found == (int)i / 3); found = i / 3; }
  return found;
}

TEST(config_validation) {
  static_assert(isValid({}));
  static_assert(isValid({.modulesX = 8}));                        // 3872 LEDs
  static_assert(isValid({.moduleWidth = 100, .moduleHeight = 40}));   // exactly 4000
  static_assert(!isValid({.moduleWidth = 4001, .moduleHeight = 1}));
  static_assert(!isValid({.modulesX = 9}));
  static_assert(!isValid({.modulesX = 0}));
  static_assert(!isValid({.moduleHeight = -1}));
  static_assert(!isValid({.moduleWidth = 4000, .moduleHeight = 4000, .modulesX = 4000, .modulesY = 4000}));
  static_assert(!isValid({.colorOrder = {0, 1, 1}}));
  static_assert(!isValid({.colorOrder = {0, 1, 3}}));
  LedMatrix bad({.modulesX = 9});
  CHECK(!bad.begin());
}

TEST(every_pixel_has_its_own_led) {
  for (bool serpentine : {false, true})
    for (bool startBottom : {false, true})
      for (int modulesY : {1, 2}) {
        LedMatrix m({.moduleWidth = 5, .moduleHeight = 4, .modulesX = 3, .modulesY = modulesY,
                     .serpentine = serpentine, .startBottom = startBottom});
        CHECK(m.begin());
        std::set<int> seen;
        for (int y = 0; y < m.height(); y++)
          for (int x = 0; x < m.width(); x++) seen.insert(ledAt(m, x, y));
        CHECK((int)seen.size() == m.ledCount() && *seen.begin() == 0 && *seen.rbegin() == m.ledCount() - 1);
      }
}

TEST(wiring_order) {
  LedMatrix zigzag({.modulesX = 6});
  CHECK(zigzag.begin());
  CHECK(ledAt(zigzag, 0, 0) == 0 && ledAt(zigzag, 21, 0) == 21);
  CHECK(ledAt(zigzag, 21, 1) == 22 && ledAt(zigzag, 0, 1) == 43);   // second row runs backwards
  CHECK(ledAt(zigzag, 22, 0) == 484);                               // second module
  LedMatrix straight({.modulesX = 2, .modulesY = 2, .serpentine = false});
  CHECK(straight.begin());
  CHECK(ledAt(straight, 0, 1) == 22 && ledAt(straight, 0, 22) == 2 * 484);
  LedMatrix bottom({.startBottom = true});
  CHECK(bottom.begin());
  CHECK(ledAt(bottom, 0, 21) == 0 && ledAt(bottom, 21, 20) == 22);
}

TEST(outside_pixels_are_ignored) {
  LedMatrix m({});
  CHECK(m.begin());
  CHECK(!m.pixel(-1, 0) && !m.pixel(0, -1) && !m.pixel(22, 0) && !m.pixel(0, 22));
  m.fillBlock(-2, -2, 3, 0xFFFFFF);
  m.fillBlock(21, 21, 5, 0xFFFFFF);
  int lit = 0;
  for (uint8_t b : encoded(m)) lit += b != 0;
  CHECK(lit == 2 * 3);
}

TEST(color_order_and_brightness) {
  LedMatrix grb({}), rgb({.colorOrder = {0, 1, 2}});
  CHECK(grb.begin() && rgb.begin());
  grb.fillBlock(0, 0, 1, 0xFF8040);
  rgb.fillBlock(0, 0, 1, 0xFF8040);
  auto g = encoded(grb), r = encoded(rgb);
  CHECK(g[0] == 0x80 && g[1] == 0xFF && g[2] == 0x40);
  CHECK(r[0] == 0xFF && r[1] == 0x80 && r[2] == 0x40);
  auto dim = encoded(rgb, 127);
  CHECK(dim[0] == 0x7F && dim[1] == 0x40 && dim[2] == 0x20);
  for (uint8_t b : encoded(rgb, 0)) CHECK(b == 0);
}

TEST(current_limit) {
  LedMatrix m({.modulesX = 6, .maxCurrentMa = 10000});
  CHECK(m.begin());
  CHECK(m.estimateCurrentMa(255) == 2904 && m.limitBrightness(255) == 255);   // dark: idle current only
  fillWhite(m);
  CHECK(m.estimateCurrentMa(255) == 2904 * 61);
  for (int b = 0; b < 256; b++) {
    uint8_t limited = m.limitBrightness(b);
    CHECK(limited <= b && m.estimateCurrentMa(limited) <= 10000);
    if (limited < b) CHECK(m.estimateCurrentMa(limited + 2) > 10000);   // not darker than needed
  }
  LedMatrix tiny({.maxCurrentMa = 100});   // less than the idle current
  CHECK(tiny.begin());
  fillWhite(tiny);
  CHECK(tiny.limitBrightness(255) == 0);
}

TEST(timing) {
  static_assert(frameMs(2904, FAST_TIMING, 40) == 67);      // 15 FPS
  static_assert(1000 / frameMs(4000, FAST_TIMING, 40) == 10);
  static_assert(1000 / frameMs(2904, CLASSIC_TIMING, 40) == 11);
  static_assert(frameMs(100, FAST_TIMING, 40) == 25);       // MAX_FPS is the limit
  static_assert(transferUs(1, CLASSIC_TIMING, 0) == RESET_US + 30);
  // Limits of the WS2812B-V5 datasheet: T0H 220..380, T1H 580..1000, low parts from 580 ns
  static_assert(FAST_TIMING.t0h * 25 >= 220 && FAST_TIMING.t0h * 25 <= 380);
  static_assert(FAST_TIMING.t1h * 25 >= 580 && FAST_TIMING.t1h * 25 <= 1000);
  static_assert(FAST_TIMING.t0l * 25 >= 580 && FAST_TIMING.t1l * 25 >= 580);
}

static int glyph(const char* s) { int g = nextGlyph(s); CHECK(*s == 0); return g; }

TEST(utf8_text) {
  CHECK(glyph("A") == 'A' - 32 && glyph("Ä") == 95 && glyph("ß") == 101);
  CHECK(glyph("–") == '-' - 32 && glyph("€") == '?' - 32 && glyph("😀") == '?' - 32);
  // Broken UTF-8 must not read past the end
  CHECK(glyph("\xC3") == '?' - 32 && glyph("\xE2\x80") == '?' - 32 && glyph("\x80") == '?' - 32);
  CHECK(textWidth("", FONT_CLASSIC, 300) == 0 && textWidth("A", FONT_CLASSIC, 300) == 15 && textWidth("Äb", FONT_CLASSIC, 200) == 22);
}

TEST(draw_text) {
  LedMatrix m({});
  CHECK(m.begin());
  drawText(m, 2, 3, "I", FONT_CLASSIC, 100, 0x102030);   // columns 1 to 3 of the glyph: 41 7F 41
  std::string picture;
  for (int y = 3; y < 10; y++) {
    for (int x = 2; x < 7; x++) picture += m.pixel(x, y)[0] ? '#' : '.';
    picture += '\n';
  }
  CHECK(picture == ".###.\n..#..\n..#..\n..#..\n..#..\n..#..\n.###.\n");
  const uint8_t* p = m.pixel(4, 5);
  CHECK(p[0] == 0x10 && p[1] == 0x20 && p[2] == 0x30);
  for (const Font* font : {&FONT_CLASSIC, &FONT_40C3})   // clipping on all sides
    for (int x = -60; x < 40; x++) drawText(m, x, x / 2, "Wide Äg", *font, 300, RAINBOW, x + 60);
}

TEST(fonts_are_complete) {
  for (const Font* font : {&FONT_CLASSIC, &FONT_40C3})
    for (int i = 0; i < GLYPH_COUNT; i++) {
      const Glyph& g = font->glyphs[i];
      CHECK(g.width >= 1 && g.width <= 12);
      int ink = 0;
      for (int c = 0; c < 12; c++) { CHECK(c < g.width || !g.columns[c]); ink |= g.columns[c]; }
      CHECK(ink || i == 0);   // only the space is empty
    }
  static_assert(largestSize(FONT_CLASSIC, 22) == 300 && largestSize(FONT_40C3, 22) == 200);
  static_assert(largestSize(FONT_40C3, 5) == 100);
}

TEST(font_40c3) {
  LedMatrix m({});
  CHECK(m.begin());
  drawText(m, 1, 5, "Äg", FONT_40C3, 100, 0xFFFFFF);   // y = 5 is the top of the capital letters
  std::string picture;
  for (int y = 2; y < 17; y++) {
    for (int x = 1; x < 16; x++) picture += m.pixel(x, y)[0] ? '#' : '.';
    picture += '\n';
  }
  CHECK(picture ==
    ".##.##.........\n"
    ".##.##.........\n"
    "...............\n"
    "...#...........\n"
    "..###..........\n"
    ".#####...######\n"
    "###.###.#######\n"
    "##...##.##...##\n"
    "##...##.##...##\n"
    "#######.##...##\n"
    "#######.#######\n"
    "##...##..###.##\n"
    "##...##......##\n"
    "........#######\n"
    ".........#####.\n"
  );
  CHECK(textWidth("Äg", FONT_40C3, 200) == 2 * 15);
  auto rows = [](const char* s, const Font& f) { Overhang o = textOverhang(s, f); return o.above * 10 + o.below; };
  CHECK(rows("Hello", FONT_40C3) == 0 && rows("Happy", FONT_40C3) == 2);
  CHECK(rows("grün", FONT_40C3) == 12 && rows("Äg", FONT_40C3) == 32);
  CHECK(rows("Äg,", FONT_CLASSIC) == 0);
}

TEST(text_sizes_in_between) {
  static_assert(scaled(4, 125) == 5 && scaled(3, 125) == 3 && scaled(-1, 125) == -2 && scaled(-4, 125) == -5);
  LedMatrix m({.modulesX = 2});
  CHECK(m.begin());
  for (const Font* font : {&FONT_CLASSIC, &FONT_40C3})
    for (const char* s : {"H", "M", "Hg", "\u00C4", "x-"})
      for (int percent = 100; percent <= 200; percent += 5) {
        // The lit area must match textWidth and textOverhang, with no lit row or column lost
        m.clear();
        drawText(m, 3, 6, s, *font, percent, 0xFFFFFF);
        int left = 99, right = -1, top = 99, bottom = -1;
        for (int y = 0; y < m.height(); y++)
          for (int x = 0; x < m.width(); x++)
            if (m.pixel(x, y)[0]) {
              if (x < left) left = x;
              if (x > right) right = x;
              if (y < top) top = y;
              bottom = y;
            }
        Overhang over = textOverhang(s, *font);
        CHECK(left == 3 && right - left + 1 == textWidth(s, *font, percent));
        if (s[0] != 'x') CHECK(top == std::max(0, 6 + scaled(-over.above, percent)));
        CHECK(bottom == std::min(21, 5 + scaled(font->capHeight + over.below, percent)));
      }
}

TEST(draw_image) {
  static constexpr const char* ROWS[] = {"R.", "GBW"};
  constexpr Image image = {ROWS, 2};
  CHECK(imageWidth(image, 2) == 6);
  LedMatrix m({});
  CHECK(m.begin());
  drawImage(m, 1, 1, image, 2);
  CHECK(m.pixel(1, 1)[0] == 255 && m.pixel(2, 2)[0] == 255 && m.pixel(1, 1)[1] == 0);
  CHECK(m.pixel(3, 1)[0] == 0 && m.pixel(1, 3)[1] == 255 && m.pixel(4, 4)[2] == 255);
  CHECK(m.pixel(6, 4)[0] == 255 && m.pixel(7, 4)[0] == 0 && m.pixel(0, 0)[0] == 0);
}

TEST(rainbow_is_smooth) {
  for (uint32_t hue = 0; hue < 1536; hue++) {
    uint32_t a = rainbow(hue), b = rainbow(hue + 1);
    int change = 0, top = 0;
    for (int shift : {0, 8, 16}) {
      int va = a >> shift & 0xFF, vb = b >> shift & 0xFF;
      change += abs(va - vb);
      if (va > top) top = va;
    }
    CHECK(top == 255 && change <= 1 && a <= 0xFFFFFF);
  }
  CHECK(rainbow(0) == rainbow(1536));
}
