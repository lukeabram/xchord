#pragma once

#include <console.h>
#include <cstddef>
#include <cstdint>
#include <etl/span.h>

// The pieces every CLI command table is built from: a command is a row with
// its name, usage and help text, and a handler. Rows are grouped with the
// object their handlers act on (the Tuner, the Motor, the TMC shell), and the
// CLI looks commands up across its groups.

constexpr size_t kMaxCliWords = 8;

// The words of one command line. words[0] is the command name.
struct CliArgs {
  size_t count;
  const char *const *words;
  const char *operator[](size_t i) const { return words[i]; }
};

enum class CliStatus : uint8_t {
  OK,
  USAGE,  // bad arguments: the CLI prints the command's usage line
  FAILED, // the handler has already printed why
};

struct CliCommand {
  const char *name;
  const char *usage; // arguments only, e.g. "<count>"; "" if none
  const char *help;
  uint8_t min_args; // not counting the name
  uint8_t max_args;
  CliStatus (*run)(void *context, const CliArgs &args, Console &out);
};

struct CliCommandGroup {
  etl::span<const CliCommand> commands;
  void *context; // passed to each handler in the group
};

// Splits line in place on whitespace into at most kMaxCliWords words. Returns
// the number of words, or kMaxCliWords + 1 if there were more.
size_t cli_split(char *line, const char *(&words)[kMaxCliWords]);

// Runs the command named by args[0], checking its argument count and printing
// "usage: <prefix><name> <usage>" when the arguments are wrong. Returns false
// if no command has that name (matching ignores case).
bool cli_dispatch(etl::span<const CliCommandGroup> groups, const CliArgs &args,
                  Console &out, const char *prefix);

// Prints one line per command: usage, then help.
void cli_print_help(etl::span<const CliCommandGroup> groups, Console &out,
                    const char *prefix);

// Argument parsers. Each accepts the whole word only and checks the range.
bool cli_parse_int(const char *text, int32_t min, int32_t max, int32_t &value);
bool cli_parse_float(const char *text, float min, float max, float &value);
// Hex, with or without 0x.
bool cli_parse_hex(const char *text, uint32_t max, uint32_t &value);
