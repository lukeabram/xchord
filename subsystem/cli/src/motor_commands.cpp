#include <cli_commands.h>

#include <limits>

namespace {
constexpr int32_t kMin = std::numeric_limits<int32_t>::min();
constexpr int32_t kMax = std::numeric_limits<int32_t>::max();

Motor &motor(void *context) { return *static_cast<Motor *>(context); }

CliStatus queued(bool accepted, Console &out) {
  if (accepted)
    return CliStatus::OK;
  out.write("motor busy: too many moves queued\r\n");
  return CliStatus::FAILED;
}

CliStatus cmd_step(void *context, const CliArgs &args, Console &out) {
  int32_t count = 0;
  if (!cli_parse_int(args[1], kMin, kMax, count))
    return CliStatus::USAGE;
  return queued(motor(context).request_steps(count), out);
}

CliStatus cmd_goto(void *context, const CliArgs &args, Console &out) {
  int32_t position = 0;
  if (!cli_parse_int(args[1], kMin, kMax, position))
    return CliStatus::USAGE;
  return queued(motor(context).request_goto(position), out);
}

CliStatus cmd_center(void *context, const CliArgs &, Console &out) {
  return queued(motor(context).request_zero(), out);
}

constexpr CliCommand kCommands[] = {
    {"step", "<count>", "move the motor by count steps (negative = left)", 1, 1,
     cmd_step},
    {"goto", "<position>", "move the motor to an absolute position", 1, 1,
     cmd_goto},
    {"center", "", "call the motor's current position 0", 0, 0, cmd_center},
};
} // namespace

CliCommandGroup motor_commands(Motor &motor) { return {kCommands, &motor}; }
