#pragma once
#include "rmt_tx.h"

struct rmt_symbol_word_t { uint32_t duration0 : 15, level0 : 1, duration1 : 15, level1 : 1; };
struct rmt_bytes_encoder_config_t {
  rmt_symbol_word_t bit0, bit1;
  struct { uint32_t msb_first : 1; } flags;
};
esp_err_t rmt_new_bytes_encoder(const rmt_bytes_encoder_config_t*, rmt_encoder_handle_t*);
