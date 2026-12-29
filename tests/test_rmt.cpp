// The RMT output against a fake driver. Checks how the driver is used, not the real signal.
#include <BlinkyLeds.h>
#include <esp_rom_sys.h>
#include <string>
#include "check.h"

using namespace blinky;

static struct Fake {
  std::string calls;                    // order of the driver calls
  rmt_tx_channel_config_t channel;
  rmt_bytes_encoder_config_t encoder;
  const uint8_t* sending = nullptr;     // buffer the hardware is still reading
  std::vector<uint8_t> sent;
  uint32_t delayUs = 0;
  int timeoutMs = 0;
  esp_err_t channelResult = ESP_OK, waitResult = ESP_OK, transmitResult = ESP_OK;
} fake;

esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t* c, rmt_channel_handle_t* out) {
  fake.channel = *c;
  if (fake.channelResult == ESP_OK) *out = (rmt_channel_handle_t)&fake;
  return fake.channelResult;
}
esp_err_t rmt_new_bytes_encoder(const rmt_bytes_encoder_config_t* c, rmt_encoder_handle_t* out) {
  fake.encoder = *c;
  *out = (rmt_encoder_handle_t)&fake;
  return ESP_OK;
}
esp_err_t rmt_enable(rmt_channel_handle_t) { fake.calls += "enable "; return ESP_OK; }
esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t, int timeoutMs) {
  fake.calls += "wait ";
  fake.timeoutMs = timeoutMs;
  if (fake.sending) CHECK(!memcmp(fake.sending, fake.sent.data(), fake.sent.size()));   // untouched while sending
  return fake.waitResult;
}
void esp_rom_delay_us(uint32_t us) { fake.calls += "delay "; fake.delayUs = us; }
esp_err_t rmt_transmit(rmt_channel_handle_t, rmt_encoder_handle_t, const void* data, size_t size, const rmt_transmit_config_t* c) {
  CHECK(c->loop_count == 0);
  fake.calls += "send ";
  fake.sending = (const uint8_t*)data;
  fake.sent.assign(fake.sending, fake.sending + size);
  return fake.transmitResult;
}

TEST(rmt_setup) {
  fake = {};
  LedMatrix m({.modulesX = 6});
  Ws2812Rmt out;
  CHECK(m.begin() && out.begin(33, m, FAST_TIMING) == ESP_OK);
  CHECK(fake.calls == "enable ");
  CHECK(fake.channel.gpio_num == 33 && fake.channel.resolution_hz == 40000000 && fake.channel.mem_block_symbols == 512);
  auto [b0, b1, flags] = fake.encoder;
  CHECK(flags.msb_first && b0.level0 && !b0.level1 && b1.level0 && !b1.level1);
  CHECK(b0.duration0 == 12 && b0.duration1 == 24 && b1.duration0 == 24 && b1.duration1 == 24);
  CHECK(out.begin(33, m, FAST_TIMING) == ESP_ERR_INVALID_STATE);
}

TEST(rmt_frames) {
  fake = {};
  LedMatrix m({});
  Ws2812Rmt out;
  CHECK(m.begin() && out.begin(33, m, CLASSIC_TIMING) == ESP_OK);
  const uint8_t* last = nullptr;
  for (int i = 0; i < 5; i++) {
    m.fillBlock(i, i, 2, 0x112233 * (i + 1));
    std::vector<uint8_t> expected(m.frameBytes());
    m.encode(expected.data(), 200);
    fake.calls.clear();
    CHECK(out.show(m, 200) == ESP_OK);
    CHECK(fake.calls == "wait delay send " && fake.delayUs == RESET_US);
    CHECK(fake.sent == expected && fake.sending != last);
    last = fake.sending;
  }
  CHECK(fake.timeoutMs * 1000 > transferUs(m.ledCount(), CLASSIC_TIMING, 100));
}

TEST(rmt_errors) {
  fake = {};
  LedMatrix m({}), other({.modulesX = 2});
  CHECK(m.begin() && other.begin());
  Ws2812Rmt unused, broken, out;
  CHECK(unused.show(m, 20) == ESP_ERR_INVALID_STATE);
  fake.channelResult = ESP_FAIL;
  CHECK(broken.begin(33, m, FAST_TIMING) == ESP_FAIL && broken.show(m, 20) == ESP_ERR_INVALID_STATE);
  fake.channelResult = ESP_OK;
  CHECK(out.begin(33, m, FAST_TIMING) == ESP_OK);
  CHECK(out.show(other, 20) == ESP_ERR_INVALID_SIZE);
  fake.calls.clear();
  fake.waitResult = ESP_ERR_TIMEOUT;
  CHECK(out.show(m, 20) == ESP_ERR_TIMEOUT && fake.calls == "wait ");   // nothing is sent
  fake.waitResult = ESP_OK;
  fake.transmitResult = ESP_FAIL;
  CHECK(out.show(m, 20) == ESP_FAIL);
}
