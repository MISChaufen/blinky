#include "LedMatrix.h"
#include <string.h>
#include <new>

namespace blinky {

bool LedMatrix::begin() {
  if (!isValid(config_)) return false;
  pixels_.reset(new (std::nothrow) uint8_t[frameBytes()]());
  return pixels_ != nullptr;
}

void LedMatrix::clear() { memset(pixels_.get(), 0, frameBytes()); }

uint8_t* LedMatrix::pixel(int x, int y) {
  if (x < 0 || x >= width() || y < 0 || y >= height()) return nullptr;
  const int w = config_.moduleWidth, h = config_.moduleHeight;
  int module = (y / h) * config_.modulesX + x / w;
  int lx = x % w;
  int ly = y % h;
  if (config_.startBottom) ly = h - 1 - ly;
  if (config_.serpentine && (ly & 1)) lx = w - 1 - lx;
  return &pixels_[(module * w * h + ly * w + lx) * 3];
}

void LedMatrix::fillRect(int x, int y, int width, int height, uint32_t rgb) {
  for (int dy = 0; dy < height; dy++)
    for (int dx = 0; dx < width; dx++)
      if (uint8_t* p = pixel(x + dx, y + dy)) {
        p[0] = rgb >> 16; p[1] = rgb >> 8; p[2] = rgb;
      }
}

uint32_t LedMatrix::estimateCurrentMa(uint8_t brightness) const {
  uint32_t sum = 0;
  for (size_t i = 0; i < frameBytes(); i++) sum += pixels_[i];
  return ledCount() + (uint64_t)sum * 20 * brightness / (255 * 255);
}

uint8_t LedMatrix::limitBrightness(uint8_t wanted) const {
  const uint32_t idle = ledCount();
  uint32_t now = estimateCurrentMa(wanted);
  if (now <= config_.maxCurrentMa) return wanted;
  if (config_.maxCurrentMa <= idle) return 0;
  return (uint64_t)wanted * (config_.maxCurrentMa - idle) / (now - idle);
}

void LedMatrix::encode(uint8_t* out, uint8_t brightness) const {
  const uint32_t scale = brightness + 1;
  for (const uint8_t* p = pixels_.get(), *end = p + frameBytes(); p < end; p += 3)
    for (uint8_t channel : config_.colorOrder) *out++ = p[channel] * scale >> 8;
}

}  // namespace blinky
