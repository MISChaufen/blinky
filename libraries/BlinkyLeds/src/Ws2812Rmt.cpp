#include "Ws2812Rmt.h"
#ifdef ESP_PLATFORM
#include <esp_rom_sys.h>
#include <new>

namespace blinky {

esp_err_t Ws2812Rmt::begin(int pin, const LedMatrix& matrix, const SignalTiming& timing) {
  if (channel_) return ESP_ERR_INVALID_STATE;
  for (auto& buffer : buffers_) {
    buffer.reset(new (std::nothrow) uint8_t[matrix.frameBytes()]);
    if (!buffer) return ESP_ERR_NO_MEM;
  }
  frameBytes_ = matrix.frameBytes();
  timeoutMs_ = 2 * transferUs(matrix.ledCount(), timing, 100) / 1000 + 100;

  rmt_tx_channel_config_t ch = {};
  ch.gpio_num = (gpio_num_t)pin;
  ch.clk_src = RMT_CLK_SRC_DEFAULT;
  ch.resolution_hz = TICK_HZ;
  ch.mem_block_symbols = 512;   // all RMT memory: tolerates interrupt delays best
  ch.trans_queue_depth = 1;
  esp_err_t err = rmt_new_tx_channel(&ch, &channel_);
  if (err != ESP_OK) return err;

  rmt_bytes_encoder_config_t enc = {};
  enc.bit0.level0 = 1; enc.bit0.duration0 = timing.t0h;
  enc.bit0.level1 = 0; enc.bit0.duration1 = timing.t0l;
  enc.bit1.level0 = 1; enc.bit1.duration0 = timing.t1h;
  enc.bit1.level1 = 0; enc.bit1.duration1 = timing.t1l;
  enc.flags.msb_first = 1;
  err = rmt_new_bytes_encoder(&enc, &encoder_);
  if (err != ESP_OK) return err;
  return rmt_enable(channel_);
}

esp_err_t Ws2812Rmt::show(const LedMatrix& matrix, uint8_t brightness) {
  if (!encoder_) return ESP_ERR_INVALID_STATE;
  if (matrix.frameBytes() != frameBytes_) return ESP_ERR_INVALID_SIZE;
  uint8_t* buffer = buffers_[next_].get();
  matrix.encode(buffer, brightness);
  esp_err_t err = rmt_tx_wait_all_done(channel_, timeoutMs_);
  if (err != ESP_OK) return err;
  esp_rom_delay_us(RESET_US);
  rmt_transmit_config_t tx = {};
  err = rmt_transmit(channel_, encoder_, buffer, frameBytes_, &tx);
  next_ ^= 1;
  return err;
}

}  // namespace blinky
#endif
