// 08_D1Mini_1GPIO
// Texts and images on up to 4000 WS2812 LEDs with a D1 Mini ESP32 and a single GPIO.
// The LED control lives in libraries/BlinkyLeds.
//
// Settings: config.h           Texts and images: content.h
// Serial monitor (115200):     "b 80" = brightness 0..255,  "?" = status

#include <BlinkyLeds.h>
#include "config.h"
#include "content.h"
#include "show.h"

blinky::LedMatrix matrix(MATRIX);
blinky::Ws2812Rmt output;
Show show(matrix, SHOW, PLAYLIST, PLAYLIST_LENGTH);

uint8_t  brightness = BRIGHTNESS;
uint8_t  shownBrightness = 0;
uint32_t nextFrameAt = 0;
uint32_t workUs = 0;          // drawing + waiting time of the last frame
uint32_t lastStart = 0;
uint32_t intervalUs = 0;      // time between the last two frames

void fail(const char* what, esp_err_t err) {
  pinMode(LED_BUILTIN, OUTPUT);
  for (;;) {
    Serial.printf("ERROR: %s: %s\n", what, esp_err_to_name(err));
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(500);
  }
}

void printStatus() {
  Serial.printf("%d LEDs, %.1f FPS, brightness %u (shown %u), approx. %lu mA, "
                "drawing + waiting %lu us, free heap %lu\n",
                matrix.ledCount(), intervalUs ? 1e6 / intervalUs : 0.0, brightness, shownBrightness,
                (unsigned long)matrix.estimateCurrentMa(shownBrightness),
                (unsigned long)workUs, (unsigned long)ESP.getFreeHeap());
}

void handleLine(const char* line) {
  int value;
  if (sscanf(line, "b %d", &value) == 1 && value >= 0 && value <= 255) {
    brightness = value;
    Serial.printf("Brightness %d\n", value);
  } else if (line[0] == '?') {
    printStatus();
  } else if (line[0]) {
    Serial.println("Commands: b 0..255 | ?");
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
  if (!matrix.begin()) fail("allocating the pixels", ESP_ERR_NO_MEM);
  esp_err_t err = output.begin(DATA_PIN, matrix, TIMING);
  if (err != ESP_OK) fail("starting the LED output", err);
  nextFrameAt = millis();
}

void loop() {
  readSerial();
  int32_t wait = nextFrameAt - millis();
  if (wait > 0) { delay(wait); return; }
  // Do not rush to catch up after a delay
  nextFrameAt = (wait < -SHOW.frameMs ? millis() : nextFrameAt) + SHOW.frameMs;

  uint32_t start = micros();
  intervalUs = start - lastStart;
  lastStart = start;
  show.nextFrame();
  shownBrightness = matrix.limitBrightness(brightness);
  esp_err_t err = output.show(matrix, shownBrightness);
  if (err != ESP_OK) fail("sending a frame", err);
  workUs = micros() - start;
}
