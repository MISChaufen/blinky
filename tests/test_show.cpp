// The playlist of the sketch 40C3 with its real settings, in every font.
#include <set>
#include "check.h"
#include "content.h"

using namespace blinky;

struct Fixture {
  LedMatrix matrix{MATRIX};
  Show show{matrix, SHOW, PLAYLIST, PLAYLIST_LENGTH};
  Fixture() { CHECK(matrix.begin()); }
};
static int widthOf(const Item& it) {
  return it.text ? textWidth(it.text, *it.font, it.textSize) : imageWidth(it.image, it.scale);
}

// The playlist as configured, and with all texts in each of the fonts
static std::vector<Item> allItems() {
  std::vector<Item> items(PLAYLIST, PLAYLIST + PLAYLIST_LENGTH);
  for (const Font* font : {&FONT_CLASSIC, &FONT_40C3})
    for (Item it : PLAYLIST)
      if (it.text) {
        it.font = font;
        it.textSize = largestSize(*font, MATRIX.height());
        items.push_back(it);
      }
  return items;
}

TEST(every_item_ends_and_is_visible) {
  Fixture f;
  for (const Item& it : allItems()) {
    bool scrolls = widthOf(it) > MATRIX.width();
    uint32_t end = scrolls ? (MATRIX.width() + widthOf(it)) / f.show.scrollStep() * SHOW.frameMs : it.seconds * 1000;
    uint32_t ms = 0, frame = 0, most = 0;
    for (; f.show.drawContent(it, ms, frame); ms += SHOW.frameMs, frame++) {
      CHECK(ms <= end + 2 * SHOW.frameMs);
      uint32_t current = f.matrix.estimateCurrentMa(255);
      if (current > most) most = current;
    }
    CHECK(ms + SHOW.frameMs >= end);
    CHECK(most > (uint32_t)MATRIX.ledCount());   // more than idle: something was lit
  }
}

TEST(playlist_advances_and_repeats) {
  Fixture f;
  std::vector<size_t> order = {0};
  for (int i = 0; i < 2000; i++) {
    f.show.nextFrame();
    if (f.show.itemIndex() != order.back()) order.push_back(f.show.itemIndex());
  }
  CHECK(order.size() > PLAYLIST_LENGTH + 1);   // at least one full round
  for (size_t i = 0; i < order.size(); i++) CHECK(order[i] == i % PLAYLIST_LENGTH);
}

TEST(stars_stay_behind_the_content) {
  Fixture f;
  int stars = 0;
  for (const Item& it : allItems())
    for (uint32_t frame = 0; f.show.drawContent(it, frame * SHOW.frameMs, frame); frame++) {
      std::vector<uint8_t> before;
      std::set<const uint8_t*> free;
      for (int y = 0; y < MATRIX.height(); y++)
        for (int x = 0; x < MATRIX.width(); x++) {
          const uint8_t* p = f.matrix.pixel(x, y);
          before.insert(before.end(), p, p + 3);
          if (f.show.isFree(x, y)) free.insert(p);
        }
      f.show.drawItem(it, frame * SHOW.frameMs, frame);
      const uint8_t* old = before.data();
      for (int y = 0; y < MATRIX.height(); y++)
        for (int x = 0; x < MATRIX.width(); x++, old += 3) {
          const uint8_t* p = f.matrix.pixel(x, y);
          if (!memcmp(p, old, 3)) continue;
          CHECK(free.count(p));
          for (int c = 0; c < 3; c++) CHECK(p[c] <= STAR_LEVEL);
          stars++;
        }
    }
  CHECK(STARS == 0 || stars > 0);
}

// First and last lit row of a text, and whether pixels are cut off
static void rowsOf(const char* s, const Font& font, int size, int& first, int& last) {
  Fixture f;
  CHECK(f.show.drawContent(text(s, 0xFFFFFF, 5, font, size), 0, 0));
  first = -1;
  for (int y = 0; y < MATRIX.height(); y++)
    for (int x = 0; x < MATRIX.width(); x++)
      if (f.matrix.pixel(x, y)[0]) { if (first < 0) first = y; last = y; }
}

TEST(texts_fit_vertically) {
  static_assert(MATRIX.height() == 22, "expected rows below are for 22 rows");
  int first, last;
  rowsOf("Hello", FONT_CLASSIC, 300, first, last);   CHECK(first == 0 && last == 20);
  rowsOf("Hello", FONT_40C3, 200, first, last);      CHECK(first == 1 && last == 20);
  rowsOf("H\u00FCtte", FONT_40C3, 200, first, last); CHECK(first == 0 && last == 21);   // umlaut fits exactly
  rowsOf("Happy", FONT_40C3, 200, first, last);      CHECK(first == 0 && last == 21);   // loses one pixel row each
  rowsOf("Hello", FONT_40C3, 125, first, last);    CHECK(first == 5 && last == 16);
  rowsOf("\u00C4pfel", FONT_40C3, 200, first, last); CHECK(first == 3 && last == 17);   // too tall: size 100
}

TEST(each_text_can_have_its_own_font) {
  constexpr Item normal = text("Hi", RAINBOW), special = text("Hi", RAINBOW, 5, FONT_40C3, 150);
  static_assert(normal.font == &FONT && normal.textSize == TEXT_SIZE);
  static_assert(special.font == &FONT_40C3 && special.textSize == 150);
}

TEST(star_gap) {
  Fixture f;
  f.matrix.fillBlock(50, 10, 1, 0x010000);
  for (int y = 0; y < MATRIX.height(); y++)
    for (int x = 0; x < MATRIX.width(); x++)
      CHECK(f.show.isFree(x, y) == (abs(x - 50) > STAR_GAP || abs(y - 10) > STAR_GAP));
}

TEST(stars_can_be_switched_off) {
  LedMatrix matrix(MATRIX);
  CHECK(matrix.begin());
  ShowConfig config = SHOW;
  config.stars = 0;
  Show show(matrix, config, PLAYLIST, PLAYLIST_LENGTH);
  std::vector<uint8_t> a(matrix.frameBytes()), b(matrix.frameBytes());
  for (const Item& it : allItems()) {
    CHECK(show.drawContent(it, 0, 5)); matrix.encode(a.data(), 255);
    CHECK(show.drawItem(it, 0, 5));    matrix.encode(b.data(), 255);
    CHECK(a == b);
  }
}

// If this fails, the wall still works, but bright frames slow it down a little.
TEST(every_frame_is_sent_in_time) {
  Fixture f;
  std::vector<uint8_t> out(f.matrix.frameBytes());
  int longest = 0;
  for (const Item& it : allItems())
    for (uint32_t frame = 0; f.show.drawItem(it, frame * SHOW.frameMs, frame); frame++) {
      f.matrix.encode(out.data(), f.matrix.limitBrightness(BRIGHTNESS));
      int64_t ones = 0, bits = out.size() * 8;
      for (uint8_t b : out) ones += __builtin_popcount(b);
      int us = (ones * (TIMING.t1h + TIMING.t1l) + (bits - ones) * (TIMING.t0h + TIMING.t0l)) / TICKS_PER_US + RESET_US;
      if (us > longest) longest = us;
    }
  CHECK(longest < SHOW.frameMs * 1000);
  printf("    %d LEDs, longest transfer %.1f ms, %.1f FPS\n", MATRIX.ledCount(), longest / 1000.0, 1000.0 / SHOW.frameMs);
}
