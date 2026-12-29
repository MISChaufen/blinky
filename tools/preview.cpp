// Writes frames as raw RGB to stdout: one round of the playlist, or with the argument
// "fonts" the same text in every font. Used by preview.py.
#include <cstdio>
#include "content.h"

static void write(blinky::LedMatrix& matrix) {
  for (int y = 0; y < matrix.height(); y++)
    for (int x = 0; x < matrix.width(); x++) fwrite(matrix.pixel(x, y), 1, 3, stdout);
}

int main(int argc, char**) {
  blinky::LedMatrix matrix(MATRIX);
  if (!matrix.begin()) return 1;
  Show show(matrix, SHOW, PLAYLIST, PLAYLIST_LENGTH);
  fprintf(stderr, "%d %d %d\n", matrix.width(), matrix.height(), SHOW.frameMs);
  if (argc > 1) {
    for (const blinky::Font* font : {&blinky::FONT_CLASSIC, &blinky::FONT_40C3}) {
      show.drawContent(text("Hi 40C3", RAINBOW, 1, *font, blinky::largestScale(*font, matrix.height())), 0, 0);
      write(matrix);
    }
    return 0;
  }
  for (bool started = false;;) {
    show.nextFrame();
    if (show.itemIndex()) started = true;
    else if (started) return 0;   // back at the first item
    write(matrix);
  }
}
