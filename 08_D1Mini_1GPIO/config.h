// Alle Einstellungen für Hardware und Anzeige. Texte und Bilder: content.h
#pragma once
#include <stdint.h>

// ================== HELLIGKEIT + STROM ==================
constexpr uint8_t  BRIGHTNESS     = 22;     // 0..255, Startwert. Im Betrieb: "b 80" im seriellen Monitor
constexpr uint32_t MAX_CURRENT_MA = 10000;  // Geschätzte Obergrenze für alle LEDs. An das Netzteil anpassen!

// ================== PANELS ==================
// Alle Module hängen hintereinander an einer Datenleitung:
// von links nach rechts, dann von oben nach unten.
constexpr int  MODULE_W         = 22;
constexpr int  MODULE_H         = 22;
constexpr int  MODULES_X        = 6;      // 6 x 484 = 2904 LEDs; 8 Module = 3872 LEDs
constexpr int  MODULES_Y        = 1;
constexpr bool SERPENTINE       = true;   // Zeilen im Zickzack verdrahtet
constexpr bool START_BOTTOM     = false;  // true: erste LED des Moduls ist unten statt oben

// Position von R, G, B in der Übertragung. WS2812B: GRB = {1, 0, 2}
constexpr uint8_t COLOR_ORDER[3] = {1, 0, 2};

// ================== SIGNAL ==================
constexpr int DATA_PIN = 33;
// true:  schnell. Null-Bits dauern nur 0,9 µs, Eins-Bits 1,2 µs (Grenzwerte der WS2812B-V5).
// false: 1,25 µs je Bit wie im alten Datenblatt. Nehmen, wenn LEDs flackern
//        oder falsche Farben zeigen (ältere WS2812B, neuere V6).
constexpr bool FAST_SIGNAL = true;

// ================== ANZEIGE ==================
constexpr int MAX_FPS      = 40;          // Bei vielen LEDs begrenzt die Datenleitung (siehe README)
constexpr int SCROLL_SPEED = 40;          // Pixel pro Sekunde, gerundet auf ganze Pixel je Bild
constexpr int TEXT_SCALE   = 3;           // 5x7-Font * 3 = 15x21 Pixel je Zeichen
constexpr int STARS        = 30;          // Funkelnde Sterne hinter Text und Bildern, 0 = aus
constexpr int STAR_LEVEL   = 110;         // Hellste Stufe der Sterne, 0..255. Dunkler = wirkt weiter hinten
constexpr int STAR_GAP     = 3;           // So viele Pixel Abstand halten Sterne zu Text und Bildern
