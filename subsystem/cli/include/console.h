#pragma once

#include <cstddef>
#include <uart_driver.h>

// Formatted output for CLI commands. Lines are formatted on the stack and
// queued on the UART; nothing allocates or waits.
class Console {
public:
  explicit Console(UARTDriver *uart) : uart_(uart) {}

  void write(const char *text);
  void write(const char *data, size_t length);
  // printf-style; output longer than one line buffer (160 bytes) is cut.
  void print(const char *format, ...) __attribute__((format(printf, 2, 3)));

private:
  UARTDriver *uart_;
};
