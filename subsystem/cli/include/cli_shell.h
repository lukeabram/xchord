#pragma once

#include <command_table.h>
#include <console.h>

// A sub-mode of the CLI with its own commands and prompt, such as "tmc".
// While a shell is active, the CLI hands it every line instead of looking the
// line up in its own tables.
class CliShell {
public:
  virtual bool active() const = 0;
  // True while a command started by the shell is still running. The CLI
  // holds further input (it stays queued) until it finishes.
  virtual bool busy() const = 0;
  // Runs one line typed while the shell is active.
  virtual void run(const CliArgs &args, Console &out) = 0;
  // Called every main loop pass, to finish running commands.
  virtual void process(Console &out) = 0;
  virtual void print_prompt(Console &out) = 0;
  // Ctrl-C.
  virtual void leave(Console &out) = 0;
  virtual ~CliShell() = default;
};
