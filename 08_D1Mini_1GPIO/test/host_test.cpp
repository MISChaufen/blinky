// PC-Test ohne Hardware:
//   g++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined test/host_test.cpp -o /tmp/t && /tmp/t
// Mit Argument schreibt er Vorschaubilder (PPM) in diesen Ordner.
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>
#include "../content.h"

#define CHECK(c) do { if (!(c)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #c); exit(1); } } while (0)

// Sendedaten müssen den Pixeln entsprechen (Farbreihenfolge, Helligkeit)
static void checkFrame(uint8_t brightness) {
  std::vector<uint8_t> out(FRAME_BYTES);
  encodeFrame(out.data(), brightness);
  for (int led = 0; led < NUM_LEDS; led++)
    for (int c = 0; c < 3; c++)
      CHECK(out[led * 3 + c] == (pixels[led][COLOR_ORDER[c]] * (brightness + 1) >> 8));
}

static int glyph(const char* s) { int g = nextGlyph(s); CHECK(*s == 0); return g; }

static void savePpm(const std::string& path) {
  FILE* f = fopen(path.c_str(), "wb");
  CHECK(f);
  fprintf(f, "P6 %d %d 255\n", MATRIX_W, MATRIX_H);
  for (int y = 0; y < MATRIX_H; y++)
    for (int x = 0; x < MATRIX_W; x++) fwrite(pixelAt(x, y), 1, 3, f);
  fclose(f);
}

int main(int argc, char** argv) {
  // Jeder Bildpunkt hat genau eine LED
  std::set<uint8_t*> seen;
  for (int y = 0; y < MATRIX_H; y++)
    for (int x = 0; x < MATRIX_W; x++) {
      uint8_t* p = pixelAt(x, y);
      CHECK(p >= &pixels[0][0] && p + 3 <= &pixels[0][0] + sizeof(pixels));
      CHECK(seen.insert(p).second);
    }
  CHECK((int)seen.size() == NUM_LEDS);
  CHECK(!pixelAt(-1, 0) && !pixelAt(0, -1) && !pixelAt(MATRIX_W, 0) && !pixelAt(0, MATRIX_H));

  // UTF-8, auch kaputtes
  CHECK(sizeof(FONT) / 5 == 102);
  CHECK(glyph("A") == 'A' - 32 && glyph("Ä") == 95 && glyph("ß") == 101);
  CHECK(glyph("–") == '-' - 32 && glyph("€") == '?' - 32 && glyph("😀") == '?' - 32);
  CHECK(glyph("\xC3") == '?' - 32 && glyph("\xE2\x80") == '?' - 32 && glyph("\x80") == '?' - 32);

  // Sendedaten und Helligkeit mit Zufallsdaten
  srand(1);
  for (int b : {0, 1, 40, 128, 255}) {
    for (int y = 0; y < MATRIX_H; y++)
      for (int x = 0; x < MATRIX_W; x++)
        for (int c = 0; c < 3; c++) pixelAt(x, y)[c] = rand();
    checkFrame(b);
  }

  // Stromgrenze bei Vollweiß
  for (int y = 0; y < MATRIX_H; y++)
    for (int x = 0; x < MATRIX_W; x++) fillBlock(x, y, 1, 0xFFFFFF);
  for (int b = 0; b < 256; b++) {
    CHECK(limitBrightness(b) <= b);
    CHECK(estimateCurrentMa(limitBrightness(b)) <= (MAX_CURRENT_MA > (uint32_t)NUM_LEDS ? MAX_CURRENT_MA : NUM_LEDS));
  }
  clearPixels();
  CHECK(limitBrightness(255) == 255 || MAX_CURRENT_MA <= (uint32_t)NUM_LEDS);

  // Ganze Playlist abspielen: endet, und die Laufschrift kommt ganz durch
  int n = 0;
  for (const Item& it : PLAYLIST) {
    uint32_t ms = 0, lit = 0;
    bool scrolls = itemWidth(it) > MATRIX_W;
    uint32_t end = scrolls ? (uint32_t)(MATRIX_W + itemWidth(it)) / SCROLL_STEP * FRAME_MS : it.seconds * 1000;
    while (drawItem(it, ms, ms / FRAME_MS * 8)) {
      for (size_t i = 0; i < sizeof(pixels); i++) lit += (&pixels[0][0])[i] != 0;
      if (argc > 1 && ms == (scrolls ? 4000u / FRAME_MS * FRAME_MS : 0u)) savePpm(std::string(argv[1]) + "/item" + std::to_string(n) + ".ppm");
      ms += FRAME_MS;
      CHECK(ms <= end + 2 * FRAME_MS);
    }
    CHECK(ms + FRAME_MS >= end && lit > 0);
    n++;
  }

  // Sterne: vorhanden, verändern Text und Bilder nie und halten Abstand
  int starCount = 0;
  for (const Item& it : PLAYLIST)
    for (uint32_t ms = 0; drawContent(it, ms, ms / FRAME_MS * 8); ms += FRAME_MS) {
      std::vector<uint8_t> before(&pixels[0][0], &pixels[0][0] + sizeof(pixels));
      std::vector<uint8_t*> allowed;
      for (int y = 0; y < MATRIX_H; y++)
        for (int x = 0; x < MATRIX_W; x++)
          if (isFree(x, y)) allowed.push_back(pixelAt(x, y));
      std::set<uint8_t*> ok(allowed.begin(), allowed.end());
      drawItem(it, ms, ms / FRAME_MS * 8);
      for (int led = 0; led < NUM_LEDS; led++)
        if (memcmp(pixels[led], &before[led * 3], 3)) {
          CHECK(ok.count(pixels[led]));
          for (int c = 0; c < 3; c++) CHECK(pixels[led][c] <= STAR_LEVEL);
          starCount++;
        }
    }
  CHECK(STARS == 0 || starCount > 0);

  // Angenommene Sendedauer muss für jedes Bild der Playlist bei BRIGHTNESS reichen
  std::vector<uint8_t> out(FRAME_BYTES);
  int longest = 0;
  for (const Item& it : PLAYLIST)
    for (uint32_t ms = 0; drawItem(it, ms, ms / FRAME_MS * 8); ms += FRAME_MS) {
      encodeFrame(out.data(), limitBrightness(BRIGHTNESS));
      int ones = 0;
      for (uint8_t b : out) ones += __builtin_popcount(b);
      int us = (ones * (T1H + T1L) + ((int)FRAME_BYTES * 8 - ones) * (T0H + T0L)) / 40 + RESET_US;
      if (us > longest) longest = us;
    }
  CHECK(longest < FRAME_MS * 1000);
  printf("OK: %d LEDs, Übertragung höchstens %.1f ms, %.1f Bilder/s, %d Pixel je Bild\n",
         NUM_LEDS, longest / 1000.0, 1000.0 / FRAME_MS, SCROLL_STEP);
}
