#include <cli.h>

namespace {
CLI &self(void *context) { return *static_cast<CLI *>(context); }
} // namespace

void CLI::add_commands(const CliCommandGroup &group) {
  if (groups_.empty()) {
    static const CliCommand kBuiltins[] = {
        {"help", "", "list commands", 0, 0, &CLI::cmd_help},
        {"stats", "", "show console UART error and drop counters", 0, 0,
         &CLI::cmd_stats},
    };
    groups_.push_back({kBuiltins, this});
  }
  if (!groups_.full())
    groups_.push_back(group);
}

void CLI::process() {
  if (shell_ != nullptr)
    shell_->process(out_);

  // While a shell command is still running, leave input queued in the UART
  // so its output is not interleaved with echo.
  while (shell_ == nullptr || !shell_->busy()) {
    if (prompt_due_) {
      prompt_due_ = false;
      if (shell_ != nullptr)
        shell_->print_prompt(out_);
    }
    uint8_t byte = 0;
    if (uart_->read(&byte, 1) == 0)
      return;
    const auto echo = [this](const char *data, size_t length) {
      out_.write(data, length);
    };
    switch (editor_.feed(byte, echo)) {
    case LineEditor<kLineCapacity>::Event::LINE:
      run_line(editor_.line());
      prompt_due_ = true;
      break;
    case LineEditor<kLineCapacity>::Event::CANCEL:
      if (shell_ != nullptr)
        shell_->leave(out_);
      prompt_due_ = true;
      break;
    case LineEditor<kLineCapacity>::Event::TOO_LONG:
      out_.print("line too long (max %u characters)\r\n",
                 static_cast<unsigned>(editor_.max_length()));
      prompt_due_ = true;
      break;
    case LineEditor<kLineCapacity>::Event::NONE:
      break;
    }
  }
}

void CLI::run_line(char *line) {
  const char *words[kMaxCliWords];
  const size_t count = cli_split(line, words);
  if (count == 0)
    return;
  if (count > kMaxCliWords) {
    out_.print("too many words (max %u)\r\n",
               static_cast<unsigned>(kMaxCliWords));
    return;
  }
  const CliArgs args{count, words};
  if (shell_ != nullptr && shell_->active()) {
    shell_->run(args, out_);
    return;
  }
  if (!cli_dispatch({groups_.data(), groups_.size()}, args, out_, ""))
    out_.print("unknown command \"%s\". Type help for a list.\r\n", words[0]);
}

CliStatus CLI::cmd_help(void *context, const CliArgs &, Console &out) {
  CLI &cli = self(context);
  out.write("Commands (Ctrl-C clears the line):\r\n");
  cli_print_help({cli.groups_.data(), cli.groups_.size()}, out, "");
  return CliStatus::OK;
}

CliStatus CLI::cmd_stats(void *context, const CliArgs &, Console &out) {
  const UARTDriver::Stats stats = self(context).uart_->stats();
  out.print("console UART: %lu rx dropped, %lu rx errors, %lu tx dropped\r\n",
            static_cast<unsigned long>(stats.rx_dropped),
            static_cast<unsigned long>(stats.rx_errors),
            static_cast<unsigned long>(stats.tx_dropped));
  return CliStatus::OK;
}
