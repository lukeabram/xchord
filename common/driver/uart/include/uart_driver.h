#pragma once

#include <command.h>
#include <driver.h>
#include <etl/array.h>
#include <etl/span.h>
#include <stm32h7xx_hal.h>

#include <ring_buffer.h>

class UARTDriver : public I_Driver {
public:
  UARTDriver() = default;
  void init(UART_HandleTypeDef *huart);
  void process() override;
  void rx();
  // void tx(etl::span<const uint8_t> b);
private:
  Command parse_cli(RingBuffer &buf);
  UART_HandleTypeDef *huart_;
  RingBuffer buf_;
};
