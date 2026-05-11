#include <uart_driver.h>

static uint8_t rx_byte;
static bool ready;

void UARTDriver::rx() {
  ready = true;
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
}

void UARTDriver::process() {
  if (ready) {
    if (rx_byte == 0x0D) {
      HAL_UART_Transmit(huart_, buf_.value().data(), buf_.value().size(),
                        HAL_MAX_DELAY);
      buf_.reset();
    } else {
      buf_.push(rx_byte);
    }
    ready = false;
  }
}
void UARTDriver::init(UART_HandleTypeDef *huart) {
  huart_ = huart;
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
}
