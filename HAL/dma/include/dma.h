#pragma once

#include <driver.h>
#include <etl/array.h>
#include <stm32h7xx_hal.h>

class DMADriver : public I_Driver {
public:
  DMADriver() = default;
  void init();
  void process() override;
  // void tx(etl::span<const uint8_t> b);
private:
  etl::array<uint16_t, 1024> dma_buffer_{};
};
