// Zeichnen, Verdrahtung, Helligkeit und Signalerzeugung.
// Reines C++ ohne Arduino, damit test/host_test.cpp es am PC prüfen kann.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "config.h"
#include "font.h"

constexpr int MATRIX_W      = MODULE_W * MODULES_X;
constexpr int MATRIX_H      = MODULE_H * MODULES_Y;
constexpr int NUM_LEDS      = MATRIX_W * MATRIX_H;

// Impulslängen eines WS2812-Bits in Schritten zu 25 ns
constexpr uint32_t TICK_HZ     = 40000000;
constexpr int      T0H = FAST_SIGNAL ? 12 : 16;   // 300 / 400 ns
constexpr int      T0L = FAST_SIGNAL ? 24 : 34;   // 600 / 850 ns
constexpr int      T1H = FAST_SIGNAL ? 24 : 32;   // 600 / 800 ns
constexpr int      T1L = FAST_SIGNAL ? 24 : 18;   // 600 / 450 ns
constexpr int      RESET_US    = 300;                     // LOW-Pause, schließt das Bild ab

// Sendedauer, wenn 10 % der Bits Einsen sind (üblich bei gedimmtem Text). Dauert ein
// helles Bild im schnellen Modus länger, wartet ledShow(), und die Bildrate sinkt etwas.
constexpr int TRANSFER_US = NUM_LEDS * 24 * (9 * (T0H + T0L) + (T1H + T1L)) / 400 + RESET_US;
constexpr int FRAME_MS    = TRANSFER_US / 1000 + 2 > 1000 / MAX_FPS ? TRANSFER_US / 1000 + 2 : 1000 / MAX_FPS;
// Jedes Bild gleich viele Pixel weiter, sonst ruckelt die Laufschrift
constexpr int SCROLL_STEP = (SCROLL_SPEED * FRAME_MS + 500) / 1000 > 1 ? (SCROLL_SPEED * FRAME_MS + 500) / 1000 : 1;

static_assert(NUM_LEDS <= 4000, "Höchstens 4000 LEDs");
static_assert(7 * TEXT_SCALE <= MATRIX_H, "TEXT_SCALE ist zu groß für die Anzeige");
static_assert(MAX_FPS >= 1 && MAX_FPS <= 100, "MAX_FPS muss zwischen 1 und 100 liegen");

// ================== PIXEL ==================
// Liegt schon in Reihenfolge der LED-Kette: [LED][R,G,B]
inline uint8_t pixels[NUM_LEDS][3];

inline void clearPixels() { memset(pixels, 0, sizeof(pixels)); }

inline uint8_t* pixelAt(int x, int y) {   // nullptr außerhalb der Anzeige
  if (x < 0 || x >= MATRIX_W || y < 0 || y >= MATRIX_H) return nullptr;
  int module = (y / MODULE_H) * MODULES_X + x / MODULE_W;
  int lx = x % MODULE_W;
  int ly = y % MODULE_H;
  if (START_BOTTOM) ly = MODULE_H - 1 - ly;
  if (SERPENTINE && (ly & 1)) lx = MODULE_W - 1 - lx;
  return pixels[module * MODULE_W * MODULE_H + ly * MODULE_W + lx];
}

inline void fillBlock(int x, int y, int size, uint32_t rgb) {
  for (int dy = 0; dy < size; dy++)
    for (int dx = 0; dx < size; dx++)
      if (uint8_t* p = pixelAt(x + dx, y + dy)) {
        p[0] = rgb >> 16; p[1] = rgb >> 8; p[2] = rgb;
      }
}

// ================== FARBEN ==================
constexpr uint32_t RAINBOW = 0xFF000000;  // Sonderwert, keine echte Farbe

inline uint32_t rainbow(uint32_t hue) {   // 6 Abschnitte zu je 256 Schritten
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

inline uint32_t paletteColor(char c) {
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

// ================== TEXT ==================
// Liest ein UTF-8-Zeichen und liefert den Index in FONT. Unbekanntes wird '?'.
inline int nextGlyph(const char*& p) {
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
    case 0x2013: case 0x2014: return '-' - 32;                // Gedankenstriche
    case 0x201C: case 0x201D: case 0x201E: return '"' - 32;   // Anführungszeichen
    case 0x2018: case 0x2019: return '\'' - 32;               // Apostroph
    default: return '?' - 32;
  }
}

inline int textWidth(const char* s) {
  int n = 0;
  while (*s) { nextGlyph(s); n++; }
  return n ? (n * 6 - 1) * TEXT_SCALE : 0;
}

inline void drawText(int x, int y, const char* s, uint32_t color, uint32_t phase) {
  while (*s && x < MATRIX_W) {
    const uint8_t* glyph = FONT[nextGlyph(s)];
    for (int col = 0; col < 5; col++)
      for (int row = 0; row < 7; row++)
        if (glyph[col] >> row & 1) {
          int px = x + col * TEXT_SCALE;
          if (px <= -TEXT_SCALE || px >= MATRIX_W) continue;
          uint32_t rgb = color == RAINBOW ? rainbow((px + TEXT_SCALE) * 12 + phase) : color;
          fillBlock(px, y + row * TEXT_SCALE, TEXT_SCALE, rgb);
        }
    x += 6 * TEXT_SCALE;
  }
}

// ================== STERNE ==================
inline bool isFree(int x, int y) {        // kein Text oder Bild im Umkreis von STAR_GAP
  for (int dy = -STAR_GAP; dy <= STAR_GAP; dy++)
    for (int dx = -STAR_GAP; dx <= STAR_GAP; dx++)
      if (const uint8_t* p = pixelAt(x + dx, y + dy))
        if (p[0] || p[1] || p[2]) return false;
  return true;
}

// Erst nach Text oder Bild aufrufen: Sterne erscheinen nur, wo genug Platz ist.
// Jeder Stern blendet in 2 s weich auf und ab und erscheint dann woanders neu.
inline void drawStars(uint32_t ms) {
  constexpr uint32_t LIFE_MS = 2000;
  constexpr uint32_t COLORS[] = {0xFFFFFF, 0xFFC040, 0x40C0FF, 0xFF60C0, 0x60FF80};
  struct { uint8_t* pixel; uint32_t rgb, level; } stars[STARS + 1];
  int count = 0;
  for (uint32_t i = 0; i < (uint32_t)STARS; i++) {
    uint32_t t = ms + i * LIFE_MS / STARS;                 // versetzt, nicht alle gleichzeitig
    uint32_t h = (t / LIFE_MS * 7919 + i) * 2654435761u;   // Zufall aus Durchgang und Nummer
    h = (h ^ h >> 15) * 2246822519u;
    h ^= h >> 13;
    int x = h % MATRIX_W;
    int y = (h >> 12) % MATRIX_H;
    if (!isFree(x, y)) continue;
    uint32_t age = t % LIFE_MS;
    uint32_t level = (age < LIFE_MS / 2 ? age : LIFE_MS - age) * STAR_LEVEL / (LIFE_MS / 2);
    stars[count++] = {pixelAt(x, y), COLORS[(h >> 24) % 5], level};
  }
  // Erst jetzt malen, damit sich Sterne nicht gegenseitig verdrängen
  for (int i = 0; i < count; i++)
    for (int c = 0; c < 3; c++)
      stars[i].pixel[c] = (stars[i].rgb >> (16 - 8 * c) & 0xFF) * stars[i].level / 255;
}

// ================== ABLAUF ==================
struct Item {
  const char*        text;     // nullptr: Bild
  const char* const* rows;
  int                rowCount;
  int                scale;
  uint32_t           color;
  int                seconds;
};

constexpr Item text(const char* s, uint32_t color, int seconds = 5) {
  return {s, nullptr, 0, TEXT_SCALE, color, seconds};
}
template <size_t N>
constexpr Item image(const char* const (&rows)[N], int scale, int seconds = 5) {
  return {nullptr, rows, (int)N, scale, 0, seconds};
}

inline int itemWidth(const Item& it) {
  if (it.text) return textWidth(it.text);
  int w = 0;
  for (int r = 0; r < it.rowCount; r++) {
    int len = strlen(it.rows[r]);
    if (len > w) w = len;
  }
  return w * it.scale;
}

// Zeichnet den Eintrag zum Zeitpunkt ms. false = Eintrag ist fertig.
inline bool drawContent(const Item& it, uint32_t ms, uint32_t phase) {
  int w = itemWidth(it);
  int x;
  if (w > MATRIX_W) {
    x = MATRIX_W - (int)(ms / FRAME_MS) * SCROLL_STEP;
    if (x <= -w) return false;
  } else {
    x = (MATRIX_W - w) / 2;
    if (ms >= (uint32_t)it.seconds * 1000) return false;
  }
  clearPixels();
  if (it.text) {
    drawText(x, (MATRIX_H - 7 * TEXT_SCALE) / 2, it.text, it.color, phase);
  } else {
    int y = (MATRIX_H - it.rowCount * it.scale) / 2;
    for (int r = 0; r < it.rowCount; r++)
      for (int c = 0; it.rows[r][c]; c++)
        if (uint32_t rgb = paletteColor(it.rows[r][c]))
          fillBlock(x + c * it.scale, y + r * it.scale, it.scale, rgb);
  }
  return true;
}

// Wie drawContent, zusätzlich mit Sternen im Hintergrund
inline bool drawItem(const Item& it, uint32_t ms, uint32_t phase) {
  if (!drawContent(it, ms, phase)) return false;
  drawStars(phase / 8 * FRAME_MS);
  return true;
}

// ================== HELLIGKEIT + STROMGRENZE ==================
// Annahme: 20 mA je Farbkanal bei vollem Wert, 1 mA Ruhestrom je LED.
inline uint32_t estimateCurrentMa(uint8_t brightness) {
  uint32_t sum = 0;
  const uint8_t* p = &pixels[0][0];
  for (size_t i = 0; i < sizeof(pixels); i++) sum += p[i];
  return NUM_LEDS + (uint64_t)sum * 20 * brightness / (255 * 255);
}

// Senkt die Helligkeit nur so weit, dass MAX_CURRENT_MA eingehalten wird.
inline uint8_t limitBrightness(uint8_t wanted) {
  uint32_t now = estimateCurrentMa(wanted);
  if (now <= MAX_CURRENT_MA) return wanted;
  if (MAX_CURRENT_MA <= (uint32_t)NUM_LEDS) return 0;
  return (uint64_t)wanted * (MAX_CURRENT_MA - NUM_LEDS) / (now - NUM_LEDS);
}

// ================== SENDEDATEN ==================
// Ein Byte je Farbe in der Reihenfolge der LEDs. Die Impulse erzeugt die RMT-Hardware.
constexpr size_t FRAME_BYTES = NUM_LEDS * 3;

inline void encodeFrame(uint8_t* out, uint8_t brightness) {
  const uint32_t scale = brightness + 1;
  for (int led = 0; led < NUM_LEDS; led++)
    for (int c = 0; c < 3; c++) *out++ = pixels[led][COLOR_ORDER[c]] * scale >> 8;
}
