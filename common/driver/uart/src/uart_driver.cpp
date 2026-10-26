#include <cstring>
#include <uart_driver.h>

static uint8_t rx_byte;

void UARTDriver::rx() {
  uint8_t byte = rx_byte;
  const uint8_t *echo = &byte;
  uint16_t echo_length = 1;

  // Terminals commonly send CRLF for Enter. Echo one newline and ignore the
  // LF half so the terminal does not advance twice.
  if (byte == '\n' && previous_was_cr_) {
    previous_was_cr_ = false;
    echo_length = 0;
  } else if (byte == '\r' || byte == '\n') {
    static const uint8_t newline[] = {'\r', '\n'};
    echo = newline;
    echo_length = sizeof(newline);
    previous_was_cr_ = byte == '\r';
  } else {
    previous_was_cr_ = false;
  }

  if (!line_ready_) {
    if (byte == '\r' || byte == '\n') {
      if (buf_.size() < sizeof(completed_line_)) {
        const auto value = buf_.value();
        memcpy(completed_line_, value.data(), value.size());
        completed_line_[value.size()] = '\0';
        line_ready_ = true;
      }
      buf_.reset();
    } else if (byte == 0x08 || byte == 0x7f) {
      if (buf_.pop()) {
        static const uint8_t erase[] = {'\b', ' ', '\b'};
        echo = erase;
        echo_length = sizeof(erase);
      } else {
        echo_length = 0;
      }
    } else if (buf_.size() < sizeof(completed_line_) - 1) {
      buf_.push(byte);
    }
  }
  if (echo_length > 0) {
    HAL_UART_Transmit(huart_, const_cast<uint8_t *>(echo), echo_length,
                      HAL_MAX_DELAY);
  }
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
}

void UARTDriver::process() {
  // UART transport has no foreground work; received lines are consumed by CLI.
}

bool UARTDriver::read_line(char *destination, size_t capacity) {
  if (!line_ready_ || capacity == 0)
    return false;
  const size_t length = strlen(completed_line_);
  const size_t copied = length < capacity - 1 ? length : capacity - 1;
  memcpy(destination, completed_line_, copied);
  destination[copied] = '\0';
  line_ready_ = false;
  return true;
}

void UARTDriver::write(const char *data, size_t length) {
  HAL_UART_Transmit(huart_,
                    reinterpret_cast<uint8_t *>(const_cast<char *>(data)),
                    length, HAL_MAX_DELAY);
}

void UARTDriver::init(UART_HandleTypeDef *huart) {
  huart_ = huart;
  buf_.reset();
  line_ready_ = false;
  previous_was_cr_ = false;
  HAL_UART_Receive_IT(huart_, &rx_byte, 1);
}