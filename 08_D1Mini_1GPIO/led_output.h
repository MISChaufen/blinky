// Gibt das LED-Signal über einen GPIO aus. Die Impulse erzeugt die RMT-Hardware
// des ESP32, die CPU füllt nur alle 256 Bit in einem kurzen Interrupt nach.
#pragma once
#include <driver/rmt_encoder.h>
#include <driver/rmt_tx.h>
#include "matrix.h"

static uint8_t frameBuf[2][FRAME_BYTES];   // einer wird gesendet, einer vorbereitet
static int nextBuf = 0;
static rmt_channel_handle_t rmtChannel = nullptr;
static rmt_encoder_handle_t rmtEncoder = nullptr;

static esp_err_t ledBegin() {
  rmt_tx_channel_config_t ch = {};
  ch.gpio_num = (gpio_num_t)DATA_PIN;
  ch.clk_src = RMT_CLK_SRC_DEFAULT;
  ch.resolution_hz = TICK_HZ;
  ch.mem_block_symbols = 512;   // gesamter RMT-Speicher: verträgt Verzögerungen am besten
  ch.trans_queue_depth = 1;
  esp_err_t err = rmt_new_tx_channel(&ch, &rmtChannel);
  if (err != ESP_OK) return err;

  rmt_bytes_encoder_config_t enc = {};
  enc.bit0.level0 = 1; enc.bit0.duration0 = T0H;
  enc.bit0.level1 = 0; enc.bit0.duration1 = T0L;
  enc.bit1.level0 = 1; enc.bit1.duration0 = T1H;
  enc.bit1.level1 = 0; enc.bit1.duration1 = T1L;
  enc.flags.msb_first = 1;
  err = rmt_new_bytes_encoder(&enc, &rmtEncoder);
  if (err != ESP_OK) return err;
  return rmt_enable(rmtChannel);
}

// Bereitet das Bild vor, wartet auf das Ende des vorigen und startet das Senden.
// Kehrt dann sofort zurück, gesendet wird im Hintergrund.
static esp_err_t ledShow(uint8_t brightness) {
  uint8_t* buf = frameBuf[nextBuf];
  encodeFrame(buf, brightness);
  esp_err_t err = rmt_tx_wait_all_done(rmtChannel, 2 * FRAME_MS + 100);
  if (err != ESP_OK) return err;
  delayMicroseconds(RESET_US);
  rmt_transmit_config_t tx = {};
  err = rmt_transmit(rmtChannel, rmtEncoder, buf, FRAME_BYTES, &tx);
  nextBuf ^= 1;
  return err;
}
