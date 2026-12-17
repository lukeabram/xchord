#pragma once

#include <cli_shell.h>
#include <command_table.h>
#include <tmc2209.h>

// The CLI's "tmc" commands for talking to TMC2209 drivers by raw hex register
// address. Usable one-shot ("tmc read 6F") or as a mode entered with "tmc"
// and left with "exit" or Ctrl-C, where each line is a tmc command.
//
// Register transfers run in the background on the TMC2209 driver's
// interrupts; process() prints each result when it arrives.
class TmcShell : public CliShell {
public:
  explicit TmcShell(TMC2209 *tmc) : tmc_(tmc) {}

  // The CLI's top-level "tmc" command.
  CliCommandGroup root_commands();

  bool active() const override { return active_; }
  bool busy() const override { return pending_ != Pending::NONE; }
  void run(const CliArgs &args, Console &out) override;
  void process(Console &out) override;
  void print_prompt(Console &out) override;
  void leave(Console &out) override;

private:
  enum class Pending : uint8_t { NONE, READ, WRITE, DUMP };

  static CliStatus cmd_tmc(void *context, const CliArgs &args, Console &out);
  static CliStatus cmd_node(void *context, const CliArgs &args, Console &out);
  static CliStatus cmd_read(void *context, const CliArgs &args, Console &out);
  static CliStatus cmd_write(void *context, const CliArgs &args, Console &out);
  static CliStatus cmd_dump(void *context, const CliArgs &args, Console &out);
  static CliStatus cmd_help(void *context, const CliArgs &args, Console &out);
  static CliStatus cmd_exit(void *context, const CliArgs &args, Console &out);

  static const CliCommand kCommands[];

  const char *prefix() const;
  // Runs one tmc command; args[0] is its name (without "tmc").
  void dispatch(const CliArgs &args, Console &out);
  bool start_read(uint8_t reg, Pending pending, Console &out);

  TMC2209 *tmc_ = nullptr;
  bool active_ = false;
  uint8_t node_ = 0;
  Pending pending_ = Pending::NONE;
  uint8_t pending_reg_ = 0;
  uint32_t pending_value_ = 0;
  size_t dump_index_ = 0;
};
