// Writes every frame of one playlist round as raw RGB to stdout. Used by preview.py.
#include <cstdio>
#include "content.h"

int main() {
  blinky::LedMatrix matrix(MATRIX);
  if (!matrix.begin()) return 1;
  Show show(matrix, SHOW, PLAYLIST, PLAYLIST_LENGTH);
  fprintf(stderr, "%d %d %d\n", matrix.width(), matrix.height(), SHOW.frameMs);
  for (bool started = false;;) {
    show.nextFrame();
    if (show.itemIndex()) started = true;
    else if (started) return 0;   // back at the first item
    for (int y = 0; y < matrix.height(); y++)
      for (int x = 0; x < matrix.width(); x++) fwrite(matrix.pixel(x, y), 1, 3, stdout);
  }
}
