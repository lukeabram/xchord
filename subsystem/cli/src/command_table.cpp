#include <command_table.h>

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
bool is_space(char c) { return isspace(static_cast<unsigned char>(c)); }

bool same_name(const char *a, const char *b) {
  for (; *a != '\0' && *b != '\0'; ++a, ++b) {
    if (tolower(static_cast<unsigned char>(*a)) !=
        tolower(static_cast<unsigned char>(*b)))
      return false;
  }
  return *a == *b;
}

const CliCommand *find(etl::span<const CliCommandGroup> groups,
                       const char *name, void *&context) {
  for (const CliCommandGroup &group : groups) {
    for (const CliCommand &command : group.commands) {
      if (same_name(command.name, name)) {
        context = group.context;
        return &command;
      }
    }
  }
  return nullptr;
}

void print_usage(const CliCommand &command, Console &out, const char *prefix) {
  out.print("usage: %s%s%s%s\r\n", prefix, command.name,
            *command.usage != '\0' ? " " : "", command.usage);
}
} // namespace

size_t cli_split(char *line, const char *(&words)[kMaxCliWords]) {
  size_t count = 0;
  while (true) {
    while (is_space(*line))
      ++line;
    if (*line == '\0')
      return count;
    if (count == kMaxCliWords)
      return kMaxCliWords + 1;
    words[count++] = line;
    while (*line != '\0' && !is_space(*line))
      ++line;
    if (*line != '\0')
      *line++ = '\0';
  }
}

bool cli_dispatch(etl::span<const CliCommandGroup> groups, const CliArgs &args,
                  Console &out, const char *prefix) {
  void *context = nullptr;
  const CliCommand *command = find(groups, args[0], context);
  if (command == nullptr)
    return false;
  const size_t arguments = args.count - 1;
  if (arguments < command->min_args || arguments > command->max_args ||
      command->run(context, args, out) == CliStatus::USAGE)
    print_usage(*command, out, prefix);
  return true;
}

void cli_print_help(etl::span<const CliCommandGroup> groups, Console &out,
                    const char *prefix) {
  char usage[40];
  for (const CliCommandGroup &group : groups) {
    for (const CliCommand &command : group.commands) {
      snprintf(usage, sizeof(usage), "%s%s%s%s", prefix, command.name,
               *command.usage != '\0' ? " " : "", command.usage);
      out.print("  %-24s %s\r\n", usage, command.help);
    }
  }
}

bool cli_parse_int(const char *text, int32_t min, int32_t max, int32_t &value) {
  errno = 0;
  char *end = nullptr;
  const long parsed = strtol(text, &end, 10);
  if (end == text || *end != '\0' || errno == ERANGE || parsed < min ||
      parsed > max)
    return false;
  value = static_cast<int32_t>(parsed);
  return true;
}

bool cli_parse_float(const char *text, float min, float max, float &value) {
  errno = 0;
  char *end = nullptr;
  const float parsed = strtof(text, &end);
  if (end == text || *end != '\0' || errno == ERANGE ||
      !std::isfinite(parsed) || parsed < min || parsed > max)
    return false;
  value = parsed;
  return true;
}

bool cli_parse_hex(const char *text, uint32_t max, uint32_t &value) {
  errno = 0;
  char *end = nullptr;
  const unsigned long parsed = strtoul(text, &end, 16);
  if (end == text || *end != '\0' || errno == ERANGE || *text == '-' ||
      parsed > max)
    return false;
  value = static_cast<uint32_t>(parsed);
  return true;
}
