// Sends frames to a WS2812 chain on one GPIO. The RMT peripheral of the ESP32 creates
// the pulses; the CPU only refills it from a short interrupt every 256 bits.
#pragma once
#ifdef ESP_PLATFORM
#include <driver/rmt_encoder.h>
#include <driver/rmt_tx.h>
#include <esp_err.h>
#include <memory>
#include "LedMatrix.h"
#include "Ws2812Timing.h"

namespace blinky {

class Ws2812Rmt {
 public:
  // Call it once, after LedMatrix::begin(). Takes all RMT memory of a classic ESP32,
  // so there can be only one output.
  esp_err_t begin(int pin, const LedMatrix& matrix, const SignalTiming& timing);

  // Prepares the frame, waits until the previous one is sent and starts sending.
  // Returns right away; the matrix can be changed again immediately.
  esp_err_t show(const LedMatrix& matrix, uint8_t brightness);

 private:
  std::unique_ptr<uint8_t[]> buffers_[2];   // one is being sent, one is being prepared
  size_t frameBytes_ = 0;
  int next_ = 0;
  int timeoutMs_ = 0;
  rmt_channel_handle_t channel_ = nullptr;
  rmt_encoder_handle_t encoder_ = nullptr;
};

}  // namespace blinky
#endif
