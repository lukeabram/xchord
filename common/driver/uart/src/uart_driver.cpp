#include <dma.h>
#include <string>
#include <uart_driver.h>

std::string FREQ_CMD = "freq";
std::string STEP_CMD = "step";

static uint8_t rx_byte;
static volatile bool ready;

extern volatile Command command_state;

void UARTDriver::rx() {
  buf_.push(rx_byte);
  ready = true;
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
}

void UARTDriver::process() {
  if (ready) {
    uint8_t received = rx_byte;
    ready = false;
    HAL_UART_Transmit(huart_, &received, 1, HAL_MAX_DELAY);
    if (received == 0x0D) {
      HAL_UART_Transmit(huart_, (uint8_t *)"\n", 1, HAL_MAX_DELAY);
      command_state = parse_cli(buf_);
      buf_.reset();
    }
    else if (received == 0x8) {
      HAL_UART_Transmit(huart_, (uint8_t *)"\b", 1, HAL_MAX_DELAY);
      buf_.pop();
    }
  }
}

Command UARTDriver::parse_cli(RingBuffer &buf) {
  if (memcmp(buf.value().data(), FREQ_CMD.data(), FREQ_CMD.size()) == 0) {
    return Command::FREQUENCY;
  } else if (memcmp(buf.value().data(), STEP_CMD.data(), STEP_CMD.size()) ==
             0) {
    return Command::STEP;
  } else {
    HAL_UART_Transmit(huart_, (uint8_t *)"unknown command: \"", 18,
                      HAL_MAX_DELAY);
    HAL_UART_Transmit(huart_, buf.value().data(), buf.value().size() - 1,
                      HAL_MAX_DELAY);
    HAL_UART_Transmit(huart_, (uint8_t *)"\"\r\n", 3, HAL_MAX_DELAY);
    return Command::NONE;
  }
}

void UARTDriver::init(UART_HandleTypeDef *huart) {
  huart_ = huart;
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
}
