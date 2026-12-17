#pragma once

#include <cli_shell.h>
#include <command_table.h>
#include <console.h>
#include <etl/vector.h>
#include <line_editor.h>
#include <subsystem.h>
#include <uart_driver.h>

// The serial command line. Bytes from the UART go through a line editor in
// the main loop; each line is split into words and looked up in the
// registered command groups, or handed to the active shell (tmc mode).
class CLI : public I_Subsystem {
public:
  explicit CLI(UARTDriver *uart) : uart_(uart), out_(uart) {}
  void init() override {}
  void process() override;

  // Call during init. Groups are listed in help in the order added.
  void add_commands(const CliCommandGroup &group);
  void add_shell(CliShell *shell) { shell_ = shell; }

private:
  static constexpr size_t kLineCapacity = 128;

  void run_line(char *line);
  static CliStatus cmd_help(void *context, const CliArgs &args, Console &out);
  static CliStatus cmd_stats(void *context, const CliArgs &args, Console &out);

  UARTDriver *uart_ = nullptr;
  Console out_;
  LineEditor<kLineCapacity> editor_;
  CliShell *shell_ = nullptr;
  bool prompt_due_ = false;
  etl::vector<CliCommandGroup, 6> groups_;
};
