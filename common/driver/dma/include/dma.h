#pragma once

#include <driver.h>
#include <etl/span.h>
#include <stm32h7xx_hal.h>

constexpr uint16_t kDmaBufferLength = 4096;
extern uint32_t dma_buffer[kDmaBufferLength];

class DMADriver : public I_Driver {

public:
  DMADriver() = default;
  void init();
  void process() override;
  etl::span<uint32_t> get_buf();
  // void tx(etl::span<const uint8_t> b);
};
