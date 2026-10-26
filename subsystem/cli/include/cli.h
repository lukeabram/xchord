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
  void report_frequency();
  void handle_center();
  bool handle_goto(const char *arguments);
  bool handle_step(const char *arguments);
  bool handle_set_freq(const char *arguments);
  bool handle_tune(const char *arguments);
  void report_invalid(const char *line);
  UARTDriver *uart_ = nullptr;
};
