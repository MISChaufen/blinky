// 08_D1Mini_1GPIO
// Texte und Bilder auf bis zu 4000 WS2812-LEDs mit einem D1 Mini ESP32.
// Nur ein GPIO, Signal aus der RMT-Hardware (kein Bitbanging).
//
// Einstellungen: config.h      Texte und Bilder: content.h
// Serieller Monitor (115200):  "b 80" = Helligkeit 0..255,  "?" = Status

#include "config.h"
#include "content.h"
#include "led_output.h"

constexpr size_t ITEM_COUNT = sizeof(PLAYLIST) / sizeof(PLAYLIST[0]);

uint8_t  brightness = BRIGHTNESS;
uint8_t  shownBrightness = 0;
size_t   itemIndex = 0;
uint32_t itemMs = 0;
uint32_t frameCount = 0;
uint32_t nextFrame = 0;
uint32_t workUs = 0;          // Rechenzeit + Wartezeit des letzten Bildes
uint32_t lastStart = 0;
uint32_t intervalUs = 0;      // Abstand der letzten beiden Bilder

void fail(const char* what, esp_err_t err) {
  pinMode(LED_BUILTIN, OUTPUT);
  for (;;) {
    Serial.printf("FEHLER: %s: %s\n", what, esp_err_to_name(err));
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(500);
  }
}

void printStatus() {
  Serial.printf("%d LEDs, %.1f Bilder/s, Helligkeit %u (ausgegeben %u), ca. %lu mA, "
                "Rechnen + Warten %lu us, freier Heap %lu\n",
                NUM_LEDS, intervalUs ? 1e6 / intervalUs : 0.0, brightness, shownBrightness,
                (unsigned long)estimateCurrentMa(shownBrightness),
                (unsigned long)workUs, (unsigned long)ESP.getFreeHeap());
}

void handleLine(const char* line) {
  int value;
  if (sscanf(line, "b %d", &value) == 1 && value >= 0 && value <= 255) {
    brightness = value;
    Serial.printf("Helligkeit %d\n", value);
  } else if (line[0] == '?') {
    printStatus();
  } else if (line[0]) {
    Serial.println("Befehle: b 0..255 | ?");
  }
}

void readSerial() {
  static char line[16];
  static size_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[len] = 0;
      len = 0;
      handleLine(line);
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  esp_err_t err = ledBegin();
  if (err != ESP_OK) fail("LED-Ausgabe starten", err);
  nextFrame = millis();
}

void loop() {
  readSerial();
  int32_t wait = nextFrame - millis();
  if (wait > 0) { delay(wait); return; }
  // Nach einer Verzögerung nicht hektisch aufholen
  nextFrame = (wait < -FRAME_MS ? millis() : nextFrame) + FRAME_MS;

  uint32_t start = micros();
  intervalUs = start - lastStart;
  lastStart = start;
  if (!drawItem(PLAYLIST[itemIndex], itemMs, frameCount * 8)) {
    itemIndex = (itemIndex + 1) % ITEM_COUNT;
    itemMs = 0;
    drawItem(PLAYLIST[itemIndex], 0, frameCount * 8);
  }
  shownBrightness = limitBrightness(brightness);
  esp_err_t err = ledShow(shownBrightness);
  if (err != ESP_OK) fail("Bild ausgeben", err);

  workUs = micros() - start;
  itemMs += FRAME_MS;
  frameCount++;
}
