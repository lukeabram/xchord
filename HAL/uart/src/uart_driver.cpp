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
}

void UARTDriver::process() {
  if (ready) {
    if (rx_byte == 0x0D) {
      // HAL_UART_Transmit(huart_, buf_.value().data(), buf_.value().size(),
      // HAL_MAX_DELAY);
      if (memcmp(buf_.value().data(), read_cmd.data(), read_cmd.size()) == 0) {
        // HAL_UART_Transmit(huart_, (uint8_t *)"ok\r\n", 4, HAL_MAX_DELAY);
        command_state = 1;
      } else {
        HAL_UART_Transmit(huart_, (uint8_t *)"unknown command\r\n", 17,
                          HAL_MAX_DELAY);
      }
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
