#pragma once

#include <etl/span.h>
#include <stdint.h>
#include <stm32h7xx_hal.h>

static uint8_t rxByte;

class UARTDriver {
public:
  explicit UARTDriver(UART_HandleTypeDef *huart);

  void init();

  bool read(uint8_t &b);
  void write(const etl::span<uint8_t> &b);

private:
};
