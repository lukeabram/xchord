#pragma once

#include <uart_driver.h>
#include <subsystem.h>

class CLI : public I_Subsystem {
public:
  explicit CLI(UARTDriver *uart) : uart_(uart) {}
  void init() override {}
  void process() override;

private:
  void execute(const char *line);
  void report_invalid(const char *line);
  UARTDriver *uart_ = nullptr;
};
