#include "show.h"

using namespace blinky;

Show::Show(LedMatrix& matrix, const ShowConfig& config, const Item* playlist, size_t count)
    : matrix_(matrix), config_(config), playlist_(playlist), count_(count) {
  int step = (config.scrollSpeed * config.frameMs + 500) / 1000;
  scrollStep_ = step > 1 ? step : 1;
  visible_.reserve(config.stars);
}

void Show::nextFrame() {
  if (!drawItem(playlist_[index_], itemMs_, frame_)) {
    index_ = (index_ + 1) % count_;
    itemMs_ = 0;
    drawItem(playlist_[index_], 0, frame_);
  }
  itemMs_ += config_.frameMs;
  frame_++;
}

bool Show::drawItem(const Item& item, uint32_t itemMs, uint32_t frame) {
  if (!drawContent(item, itemMs, frame)) return false;
  drawStars(frame * config_.frameMs);
  return true;
}

bool Show::drawContent(const Item& item, uint32_t itemMs, uint32_t frame) {
  int size = item.textSize;
  int w, h, above = 0;   // above: pixels of umlauts over the capital letters
  if (item.text) {
    Overhang over = textOverhang(item.text, *item.font);
    int rows = over.above + item.font->capHeight + over.below;
    // Losing one row of the font at the top and bottom keeps a text readable, more does not
    while (size > 100 && scaled(rows - 2, size) > matrix_.height()) size = (size - 1) / 100 * 100;
    w = textWidth(item.text, *item.font, size);
    above = -scaled(-over.above, size);
    h = above + scaled(item.font->capHeight + over.below, size);
  } else {
    w = imageWidth(item.image, item.scale);
    h = item.image.rowCount * item.scale;
  }
  int x;
  if (w > matrix_.width()) {
    x = matrix_.width() - (int)(itemMs / config_.frameMs) * scrollStep_;
    if (x <= -w) return false;
  } else {
    x = (matrix_.width() - w) / 2;
    if (itemMs >= (uint32_t)item.seconds * 1000) return false;
  }
  int y = (matrix_.height() - h) / 2;
  matrix_.clear();
  if (item.text) drawText(matrix_, x, y + above, item.text, *item.font, size, item.color, frame * 8);
  else           drawImage(matrix_, x, y, item.image, item.scale);
  return true;
}

bool Show::isFree(int x, int y) {
  for (int dy = -config_.starGap; dy <= config_.starGap; dy++)
    for (int dx = -config_.starGap; dx <= config_.starGap; dx++)
      if (const uint8_t* p = matrix_.pixel(x + dx, y + dy))
        if (p[0] || p[1] || p[2]) return false;
  return true;
}

// Call it after the text or image: stars only appear where there is enough room.
// Each star fades in and out within 2 s and then reappears somewhere else.
void Show::drawStars(uint32_t ms) {
  constexpr uint32_t LIFE_MS = 2000;
  constexpr uint32_t COLORS[] = {0xFFFFFF, 0xFFC040, 0x40C0FF, 0xFF60C0, 0x60FF80};
  visible_.clear();
  for (uint32_t i = 0; i < (uint32_t)config_.stars; i++) {
    uint32_t t = ms + i * LIFE_MS / config_.stars;         // staggered, not all at once
    uint32_t h = (t / LIFE_MS * 7919 + i) * 2654435761u;   // random from round and number
    h = (h ^ h >> 15) * 2246822519u;
    h ^= h >> 13;
    int x = h % matrix_.width();
    int y = (h >> 12) % matrix_.height();
    if (!isFree(x, y)) continue;
    uint32_t age = t % LIFE_MS;
    uint32_t level = (age < LIFE_MS / 2 ? age : LIFE_MS - age) * config_.starLevel / (LIFE_MS / 2);
    visible_.push_back({matrix_.pixel(x, y), COLORS[(h >> 24) % 5], level});
  }
  // Paint only now, so that stars do not push each other away
  for (const Star& star : visible_)
    for (int c = 0; c < 3; c++)
      star.pixel[c] = (star.rgb >> (16 - 8 * c) & 0xFF) * star.level / 255;
}
