// Plays the playlist: centers or scrolls texts and images, with stars behind them.
// Plain C++ without Arduino headers, so it can be tested on a PC.
#pragma once
#include <BlinkyLeds.h>
#include <vector>

struct Item {
  const char*   text;      // nullptr: image
  blinky::Image image;
  int           scale;     // image only: LEDs per pixel
  int           textSize;  // text only: percent, may be lowered by drawContent
  uint32_t      color;     // text only
  const blinky::Font* font;   // text only
  int           seconds;   // ignored when the item scrolls
};

struct ShowConfig {
  int frameMs;
  int scrollSpeed;   // pixels per second
  int stars;
  int starLevel;
  int starGap;
};

class Show {
 public:
  Show(blinky::LedMatrix& matrix, const ShowConfig& config, const Item* playlist, size_t count);

  // Draws the next frame and moves on to the next item when one is finished.
  void nextFrame();

  // Draws one item at a point in time. false: the item is finished, nothing was drawn.
  bool drawItem(const Item& item, uint32_t itemMs, uint32_t frame);
  // The same without stars.
  // A text that is much too tall for the wall, such as "Äpfel" in large letters, gets smaller.
  bool drawContent(const Item& item, uint32_t itemMs, uint32_t frame);

  // true if there is no text or image within starGap pixels.
  bool isFree(int x, int y);
  // Every frame moves by the same number of pixels, otherwise scrolling stutters.
  int scrollStep() const { return scrollStep_; }
  size_t itemIndex() const { return index_; }

 private:
  struct Star { uint8_t* pixel; uint32_t rgb, level; };

  void drawStars(uint32_t ms);

  blinky::LedMatrix& matrix_;
  ShowConfig config_;
  const Item* playlist_;
  size_t count_;
  int scrollStep_;
  size_t index_ = 0;
  uint32_t itemMs_ = 0;
  uint32_t frame_ = 0;
  std::vector<Star> visible_;
};
