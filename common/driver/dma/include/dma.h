#pragma once

#include <driver.h>
#include <etl/span.h>
#include <stm32h7xx_hal.h>

// Buffer length is in 32-bit words (two 16-bit I2S DMA transfers per word).
constexpr uint16_t kDmaBufferLength = 8192;
extern uint32_t dma_buffer[kDmaBufferLength];
extern volatile uint32_t *block;
extern volatile bool block_ready;

class DMADriver : public I_Driver {

public:
  DMADriver() = default;
  void init();
  void process() override;
  etl::span<uint32_t> get_buf();
  // void tx(etl::span<const uint8_t> b);
};


