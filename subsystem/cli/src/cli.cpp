#include <cli.h>
#include <command.h>
#include <microphone.h>

#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

void CLI::process() {
  char line[256];
  if (uart_ != nullptr && uart_->read_line(line, sizeof(line))) execute(line);
}

void CLI::execute(const char *line) {
  while (isspace(static_cast<unsigned char>(*line))) ++line;
  if (strcmp(line, "freq") == 0) {
    if (latest_fft_result_ready) {
      char message[80];
      const int written = snprintf(
          message, sizeof(message), "FFT peak: %f Hz (bin %lu)\r\n",
          static_cast<double>(latest_fft_frequency_hz),
          static_cast<unsigned long>(latest_fft_bin));
      if (written > 0)
        uart_->write(message, static_cast<size_t>(written));
    } else {
      uart_->write("FFT result not ready\r\n", 22);
    }
    return;
  } else if (strcmp(line, "center") == 0) {
    command_state = Command::CENTER;
    return;
  } else if (strcmp(line, "left") == 0) {
    command_state = Command::STEP_LEFT;
    return;
  } else if (strcmp(line, "right") == 0) {
    command_state = Command::STEP_RIGHT;
    return;
  } else if (strncmp(line, "step", 4) == 0 && isspace(static_cast<unsigned char>(line[4]))) {
    const char *number = line + 4;
    while (isspace(static_cast<unsigned char>(*number))) ++number;

    errno = 0;
    char *end = nullptr;
    const unsigned long count = strtoul(number, &end, 10);
    while (isspace(static_cast<unsigned char>(*end))) ++end;

    if (*number != '\0' && end != number && *end == '\0' && errno != ERANGE &&
        count > 0 && count <= std::numeric_limits<uint16_t>::max()) {
      steps = static_cast<uint16_t>(count);
      command_state = Command::STEP;
      return;
    }
  }

  report_invalid(line);
}

void CLI::report_invalid(const char *line) {
  char message[288];
  const int written = snprintf(message, sizeof(message),
                               "unknown or invalid command: \"%s\"\r\n", line);
  if (written > 0) uart_->write(message, static_cast<size_t>(written));
}
