// What is shown: draw images, then add them to PLAYLIST.
#pragma once
#include "config.h"
#include "show.h"

constexpr Item text(const char* s, uint32_t color, int seconds = 5,
                    const blinky::Font& font = FONT, int size = TEXT_SIZE) {
  return {s, {}, 1, size, color, &font, seconds};
}
template <size_t N>
constexpr Item image(const char* const (&rows)[N], int scale, int seconds = 5) {
  return {nullptr, {rows, (int)N}, scale, 100, 0, nullptr, seconds};
}

// ================== IMAGES ==================
// One character = one pixel:
//   R red   G green   B blue   Y yellow   C cyan   M magenta   O orange   W white
//   . or space = off
constexpr const char* HEART[] = {
  ".RR.RR.",
  "RRRRRRR",
  "RRRRRRR",
  ".RRRRR.",
  "..RRR..",
  "...R...",
};

constexpr const char* INVADER[] = {
  "..G.....G..",
  "...G...G...",
  "..GGGGGGG..",
  ".GG.GGG.GG.",
  "GGGGGGGGGGG",
  "G.GGGGGGG.G",
  "G.G.....G.G",
  "...GG.GG...",
};

constexpr const char* SMILEY[] = {
  "..YYYYYY..",
  ".YYYYYYYY.",
  "YYBYYYYBYY",
  "YYBYYYYBYY",
  "YYYYYYYYYY",
  "YYRYYYYRYY",
  "YYYRRRRYYY",
  ".YYYYYYYY.",
  "..YYYYYY..",
};

// ================== PLAYLIST ==================
// text(content, color, seconds)      color: 0xRRGGBB or RAINBOW
// image(image, scale, seconds)
// A text can have its own font and size:  text("Hi", RAINBOW, 5, blinky::FONT_40C3, 200)
// Anything too wide for the wall scrolls through once (seconds are ignored then).
using blinky::RAINBOW;

constexpr Item PLAYLIST[] = {
  text("Model:Citizen from MiSChaufen", RAINBOW),
  image(HEART, 3, 3),
  text("Hello!", 0x00B4FF, 3),
  image(INVADER, 2, 3),
  image(SMILEY, 2, 3),
};
constexpr size_t PLAYLIST_LENGTH = sizeof(PLAYLIST) / sizeof(PLAYLIST[0]);

constexpr ShowConfig SHOW = {
  .frameMs     = blinky::frameMs(MATRIX.ledCount(), TIMING, MAX_FPS),
  .scrollSpeed = SCROLL_SPEED,
  .stars       = STARS,
  .starLevel   = STAR_LEVEL,
  .starGap     = STAR_GAP,
};
