// Was angezeigt wird: Bilder zeichnen, dann in PLAYLIST eintragen.
#pragma once
#include "matrix.h"

// ================== BILDER ==================
// Ein Zeichen = ein Pixel:
//   R rot   G grün   B blau   Y gelb   C cyan   M magenta   O orange   W weiß
//   . oder Leerzeichen = aus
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

// ================== ABLAUF ==================
// text(Inhalt, Farbe, Sekunden)      Farbe: 0xRRGGBB oder RAINBOW
// image(Bild, Vergrößerung, Sekunden)
// Passt etwas nicht auf die Anzeige, läuft es einmal durch (Sekunden zählen dann nicht).
constexpr Item PLAYLIST[] = {
  text("Model:Citizen from MiSChaufen", RAINBOW),
  image(HEART, 3, 3),
  text("Hallo!", 0x00B4FF, 3),
  image(INVADER, 2, 3),
  image(SMILEY, 2, 3),
};
