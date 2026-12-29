// Pixel buffer for a wall of chained LED modules: wiring, brightness, current limit.
// Plain C++ without Arduino headers, so it can be tested on a PC.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <memory>

namespace blinky {

constexpr int MAX_LEDS = 4000;

// Modules are chained left to right, then top to bottom.
struct MatrixConfig {
  int      moduleWidth   = 22;
  int      moduleHeight  = 22;
  int      modulesX      = 1;
  int      modulesY      = 1;
  bool     serpentine    = true;        // rows inside a module are wired in a zigzag
  bool     startBottom   = false;       // true: first LED of a module is at the bottom
  uint8_t  colorOrder[3] = {1, 0, 2};   // R, G, B in sending order. WS2812B: GRB = {1, 0, 2}
  uint32_t maxCurrentMa  = 2000;        // estimated limit for all LEDs together

  constexpr int width() const { return moduleWidth * modulesX; }
  constexpr int height() const { return moduleHeight * modulesY; }
  constexpr int ledCount() const { return width() * height(); }
};

constexpr bool isValid(const MatrixConfig& c) {
  for (int side : {c.moduleWidth, c.moduleHeight, c.modulesX, c.modulesY})
    if (side < 1 || side > MAX_LEDS) return false;
  if ((int64_t)c.moduleWidth * c.modulesX * c.moduleHeight > MAX_LEDS) return false;
  if ((int64_t)c.moduleWidth * c.modulesX * c.moduleHeight * c.modulesY > MAX_LEDS) return false;
  int seen = 0;
  for (uint8_t channel : c.colorOrder) {
    if (channel > 2) return false;
    seen |= 1 << channel;
  }
  return seen == 7;
}

class LedMatrix {
 public:
  explicit LedMatrix(const MatrixConfig& config) : config_(config) {}

  // Allocates the pixels. false: invalid configuration or not enough memory.
  // Call it once before anything else.
  bool begin();

  int width() const { return config_.width(); }
  int height() const { return config_.height(); }
  int ledCount() const { return config_.ledCount(); }
  size_t frameBytes() const { return (size_t)ledCount() * 3; }

  void clear();
  // The R, G, B bytes of a pixel, or nullptr outside the wall. x = 0, y = 0 is top left.
  uint8_t* pixel(int x, int y);
  // Paint a square or a rectangle. Parts outside the wall are cut off.
  void fillBlock(int x, int y, int size, uint32_t rgb) { fillRect(x, y, size, size, rgb); }
  void fillRect(int x, int y, int width, int height, uint32_t rgb);

  // Estimate: 20 mA per color channel at full level plus 1 mA idle per LED.
  uint32_t estimateCurrentMa(uint8_t brightness) const;
  // Lowers the brightness only as far as needed to stay within maxCurrentMa.
  uint8_t limitBrightness(uint8_t wanted) const;

  // Writes frameBytes() bytes in sending order, scaled to the brightness.
  void encode(uint8_t* out, uint8_t brightness) const;

 private:
  MatrixConfig config_;
  std::unique_ptr<uint8_t[]> pixels_;   // R, G, B per LED, in the order of the LED chain
};

}  // namespace blinky
