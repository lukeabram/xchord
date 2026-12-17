#include <tmc_shell.h>

namespace {
// Readable TMC2209 registers, as listed in the datasheet register map.
constexpr uint8_t kReadableRegisters[] = {0x00, 0x01, 0x02, 0x05, 0x06,
                                          0x07, 0x12, 0x41, 0x6A, 0x6B,
                                          0x6C, 0x6F, 0x70, 0x71, 0x72};

TmcShell &self(void *context) { return *static_cast<TmcShell *>(context); }
} // namespace

CliCommandGroup TmcShell::root_commands() {
  static const CliCommand kRoot[] = {
      {"tmc", "[command]",
       "TMC2209 registers: tmc help lists commands, tmc alone enters tmc mode",
       0, 3, &TmcShell::cmd_tmc},
  };
  return {kRoot, this};
}

const CliCommand TmcShell::kCommands[] = {
    {"node", "<0-3>", "select driver address (MS1/MS2)", 1, 1,
     &TmcShell::cmd_node},
    {"read", "<reg>", "read a register", 1, 1, &TmcShell::cmd_read},
    {"write", "<reg> <val>", "write a register, confirmed via IFCNT", 2, 2,
     &TmcShell::cmd_write},
    {"dump", "", "read all readable registers", 0, 0, &TmcShell::cmd_dump},
    {"help", "", "list tmc commands (numbers in hex)", 0, 0,
     &TmcShell::cmd_help},
    {"exit", "", "leave tmc mode", 0, 0, &TmcShell::cmd_exit},
};

// Usage lines read "tmc read <reg>" one-shot and "read <reg>" in tmc mode.
const char *TmcShell::prefix() const { return active_ ? "" : "tmc "; }

void TmcShell::dispatch(const CliArgs &args, Console &out) {
  const CliCommandGroup groups[] = {{kCommands, this}};
  if (!cli_dispatch(groups, args, out, prefix()))
    out.print("unknown tmc command \"%s\". Type %shelp for a list.\r\n",
              args[0], prefix());
}

CliStatus TmcShell::cmd_tmc(void *context, const CliArgs &args, Console &out) {
  TmcShell &shell = self(context);
  if (args.count == 1) {
    if (!shell.active_) {
      shell.active_ = true;
      out.print("Entered TMC2209 mode on node %u. Type help for commands, "
                "exit or Ctrl-C to leave.\r\n",
                shell.node_);
    }
    return CliStatus::OK;
  }
  shell.dispatch({args.count - 1, args.words + 1}, out);
  return CliStatus::OK;
}

void TmcShell::run(const CliArgs &args, Console &out) { dispatch(args, out); }

void TmcShell::print_prompt(Console &out) {
  if (active_)
    out.print("tmc[%u]> ", node_);
}

void TmcShell::leave(Console &out) {
  if (!active_)
    return;
  active_ = false;
  out.write("Left TMC2209 mode.\r\n");
}

CliStatus TmcShell::cmd_exit(void *context, const CliArgs &, Console &out) {
  TmcShell &shell = self(context);
  if (!shell.active_)
    out.write("Not in TMC2209 mode.\r\n");
  shell.leave(out);
  return CliStatus::OK;
}

CliStatus TmcShell::cmd_help(void *context, const CliArgs &, Console &out) {
  TmcShell &shell = self(context);
  const CliCommandGroup groups[] = {{kCommands, context}};
  out.write("tmc commands (numbers in hex):\r\n");
  cli_print_help(groups, out, shell.prefix());
  return CliStatus::OK;
}

CliStatus TmcShell::cmd_node(void *context, const CliArgs &args, Console &out) {
  TmcShell &shell = self(context);
  uint32_t node = 0;
  if (!cli_parse_hex(args[1], 3, node))
    return CliStatus::USAGE;
  shell.node_ = static_cast<uint8_t>(node);
  out.print("Node %u\r\n", shell.node_);
  return CliStatus::OK;
}

CliStatus TmcShell::cmd_read(void *context, const CliArgs &args, Console &out) {
  uint32_t reg = 0;
  if (!cli_parse_hex(args[1], 0x7F, reg))
    return CliStatus::USAGE;
  return self(context).start_read(static_cast<uint8_t>(reg), Pending::READ, out)
             ? CliStatus::OK
             : CliStatus::FAILED;
}

CliStatus TmcShell::cmd_write(void *context, const CliArgs &args,
                              Console &out) {
  TmcShell &shell = self(context);
  uint32_t reg = 0;
  uint32_t value = 0;
  if (!cli_parse_hex(args[1], 0x7F, reg) ||
      !cli_parse_hex(args[2], 0xFFFFFFFF, value))
    return CliStatus::USAGE;
  if (!shell.tmc_->start_write(shell.node_, static_cast<uint8_t>(reg), value)) {
    out.write("tmc: driver busy or not initialised\r\n");
    return CliStatus::FAILED;
  }
  shell.pending_ = Pending::WRITE;
  shell.pending_reg_ = static_cast<uint8_t>(reg);
  shell.pending_value_ = value;
  return CliStatus::OK;
}

CliStatus TmcShell::cmd_dump(void *context, const CliArgs &, Console &out) {
  TmcShell &shell = self(context);
  shell.dump_index_ = 0;
  return shell.start_read(kReadableRegisters[0], Pending::DUMP, out)
             ? CliStatus::OK
             : CliStatus::FAILED;
}

bool TmcShell::start_read(uint8_t reg, Pending pending, Console &out) {
  if (!tmc_->start_read(node_, reg)) {
    out.write("tmc: driver busy or not initialised\r\n");
    pending_ = Pending::NONE;
    return false;
  }
  pending_ = pending;
  pending_reg_ = reg;
  return true;
}

void TmcShell::process(Console &out) {
  TMC2209::Result result;
  uint32_t value = 0;
  if (pending_ == Pending::NONE || !tmc_->poll(result, value))
    return;

  if (pending_ == Pending::WRITE) {
    out.print("0x%02X <- 0x%08lX: %s\r\n", pending_reg_,
              static_cast<unsigned long>(pending_value_),
              TMC2209::to_string(result));
    pending_ = Pending::NONE;
    return;
  }

  if (result == TMC2209::Result::OK)
    out.print("0x%02X = 0x%08lX\r\n", pending_reg_,
              static_cast<unsigned long>(value));
  else
    out.print("0x%02X: %s\r\n", pending_reg_, TMC2209::to_string(result));

  if (pending_ == Pending::DUMP && ++dump_index_ < sizeof(kReadableRegisters)) {
    start_read(kReadableRegisters[dump_index_], Pending::DUMP, out);
    return;
  }
  pending_ = Pending::NONE;
}
