#include <cli.h>
#include <command.h>
#include <microphone.h>

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
int32_t parse_integer(const char *text, bool &valid) {
  while (isspace(static_cast<unsigned char>(*text)))
    ++text;

  errno = 0;
  char *end = nullptr;
  const long value = strtol(text, &end, 10);
  while (isspace(static_cast<unsigned char>(*end)))
    ++end;

  valid = *text != '\0' && end != text && *end == '\0' && errno != ERANGE &&
          value >= std::numeric_limits<int32_t>::min() &&
          value <= std::numeric_limits<int32_t>::max();
  return valid ? static_cast<int32_t>(value) : 0;
}

float parse_float(const char *text, bool &valid) {
  while (isspace(static_cast<unsigned char>(*text)))
    ++text;

  errno = 0;
  char *end = nullptr;
  const float value = strtof(text, &end);
  while (isspace(static_cast<unsigned char>(*end)))
    ++end;

  valid = *text != '\0' && end != text && *end == '\0' && errno != ERANGE &&
          std::isfinite(value);
  return valid ? value : 0.0f;
}
} // namespace

void CLI::process() {
  char line[256];
  if (uart_ != nullptr && uart_->read_line(line, sizeof(line)))
    execute(line);
}

void CLI::execute(const char *line) {
  while (isspace(static_cast<unsigned char>(*line)))
    ++line;
  if (strcmp(line, "freq") == 0) {
    report_frequency();
    return;
  } else if (strcmp(line, "center") == 0) {
    handle_center();
    return;
  } else if (strncmp(line, "goto", 4) == 0 &&
             isspace(static_cast<unsigned char>(line[4]))) {
    if (handle_goto(line + 4))
      return;
  } else if (strncmp(line, "step", 4) == 0 &&
             isspace(static_cast<unsigned char>(line[4]))) {
    if (handle_step(line + 4))
      return;
  } else if (strncmp(line, "setFreq", 7) == 0 &&
             isspace(static_cast<unsigned char>(line[7]))) {
    if (handle_set_freq(line + 7))
      return;
  } else if (strncmp(line, "tune", 4) == 0 &&
             isspace(static_cast<unsigned char>(line[4]))) {
    if (handle_tune(line + 4))
      return;
  }

  report_invalid(line);
}

void CLI::report_frequency() {
  if (latest_fft_result_ready) {
    char message[80];
    const int written = snprintf(message, sizeof(message),
                                 "FFT peak: %f Hz (bin %lu, %lu cycles)\r\n",
                                 static_cast<double>(latest_fft_frequency_hz),
                                 static_cast<unsigned long>(latest_fft_bin),
                                 static_cast<unsigned long>(latest_fft_cycles));
    printf("Size of freq stack: %u\r\n", freqs.size());
    printf("Freqs: %s\r\n", freqs.toString().c_str());
    if (written > 0)
      uart_->write(message, static_cast<size_t>(written));
  } else {
    uart_->write("FFT result not ready\r\n", 22);
  }
}

void CLI::handle_center() { command_state = Command::CENTER; }

bool CLI::handle_goto(const char *arguments) {
  bool valid = false;
  const int32_t target = parse_integer(arguments, valid);
  if (!valid)
    return false;

  target_position = target;
  command_state = Command::GOTO;
  return true;
}

bool CLI::handle_step(const char *arguments) {
  bool valid = false;
  const int32_t count = parse_integer(arguments, valid);
  if (!valid)
    return false;

  steps = count;
  command_state = Command::STEP;
  return true;
}

bool CLI::handle_set_freq(const char *arguments) {
  bool valid = false;
  const float frequency = parse_float(arguments, valid);
  if (!valid || frequency <= 0.0f)
    return false;

  set_frequency(frequency);
  return true;
}

bool CLI::handle_tune(const char *arguments) {
  bool valid = false;
  const float frequency = parse_float(arguments, valid);
  if (!valid || frequency <= 0.0f)
    return false;

  tune(frequency);
  return true;
}

void CLI::report_invalid(const char *line) {
  char message[288];
  const int written = snprintf(message, sizeof(message),
                               "unknown or invalid command: \"%s\"\r\n", line);
  if (written > 0)
    uart_->write(message, static_cast<size_t>(written));
}
