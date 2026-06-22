#include <dma.h>
#include <string>
#include <uart_driver.h>

std::string read_cmd = "read";

static uint8_t rx_byte;
static bool ready;

extern volatile uint8_t command_state;

void UARTDriver::rx() {
  ready = true;
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
  buf_.push(rx_byte);
}

void UARTDriver::process() {
  if (ready) {
    HAL_UART_Transmit(huart_, &rx_byte, 1, HAL_MAX_DELAY);
    if (buf_.value()[buf_.size() - 1] == 0x0D) {
      HAL_UART_Transmit(huart_, (uint8_t *)"\n", 1, HAL_MAX_DELAY);
      if (memcmp(buf_.value().data(), read_cmd.data(), read_cmd.size()) == 0) {
        command_state = 1;
        // HAL_UART_Transmit(huart_, (uint8_t *)"good command\r\n", 14,
        // HAL_MAX_DELAY);
      } else {
        HAL_UART_Transmit(huart_, (uint8_t *)"unknown command\r\n", 17,
                          HAL_MAX_DELAY);
      }
      buf_.reset();
    } else {
    }
    ready = false;
  }
}

void UARTDriver::init(UART_HandleTypeDef *huart) {
  huart_ = huart;
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
}
