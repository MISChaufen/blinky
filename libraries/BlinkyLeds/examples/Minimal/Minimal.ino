// Smallest use of the library: rainbow text on one 22x22 module at GPIO 33.
#include <BlinkyLeds.h>

blinky::LedMatrix matrix({.modulesX = 1, .maxCurrentMa = 1500});
blinky::Ws2812Rmt output;

void setup() {
  Serial.begin(115200);
  if (!matrix.begin() || output.begin(33, matrix, blinky::FAST_TIMING) != ESP_OK) {
    Serial.println("ERROR: cannot start the LEDs");
    while (true) delay(1000);
  }
}

void loop() {
  static uint32_t phase = 0;
  matrix.clear();
  blinky::drawText(matrix, 0, 7, "Hi!", blinky::FONT_CLASSIC, 100, blinky::RAINBOW, phase += 16);
  output.show(matrix, matrix.limitBrightness(20));
  delay(25);
}
