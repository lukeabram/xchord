#pragma once

#include <driver.h>
#include <stm32h7xx_hal.h>

// Buffer length is in 32-bit words, one 24-bit I2S DMA transfer per word.
constexpr uint16_t kDmaBufferLength = 8192;
extern uint32_t dma_buffer[kDmaBufferLength];
extern volatile uint32_t *block;
extern volatile bool block_ready;

class DMADriver : public I_Driver {

public:
  DMADriver() = default;
  void init();
  void process() override;
};
