// Stand-in for Espressif's RMT driver, only what Ws2812Rmt uses. See test_rmt.cpp.
#pragma once
#include <esp_err.h>
#include <stddef.h>
#include <stdint.h>

typedef int gpio_num_t;
typedef struct rmt_channel* rmt_channel_handle_t;
typedef struct rmt_encoder* rmt_encoder_handle_t;
enum { RMT_CLK_SRC_DEFAULT = 1 };

struct rmt_tx_channel_config_t {
  gpio_num_t gpio_num;
  int clk_src;
  uint32_t resolution_hz;
  size_t mem_block_symbols;
  size_t trans_queue_depth;
};
struct rmt_transmit_config_t { int loop_count; };

esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t*, rmt_channel_handle_t*);
esp_err_t rmt_enable(rmt_channel_handle_t);
esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t, int timeoutMs);
esp_err_t rmt_transmit(rmt_channel_handle_t, rmt_encoder_handle_t, const void*, size_t, const rmt_transmit_config_t*);
