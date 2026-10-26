#pragma once
#include <char_stack.h>
#include <driver.h>
#include <etl/array.h>
#include <etl/span.h>
#include <stm32h7xx_hal.h>

void uart_irq_init();

class UARTDriver : public I_Driver {
public:
  UARTDriver() = default;
  void init(UART_HandleTypeDef *huart);
  void process() override;
  void rx();
  bool read_line(char *destination, size_t capacity);
  void write(const char *data, size_t length);

private:
  UART_HandleTypeDef *huart_;
  CharStack buf_;
  char completed_line_[256]{};
  volatile bool line_ready_ = false;
  bool previous_was_cr_ = false;
};
