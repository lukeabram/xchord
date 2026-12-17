#include <console.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

void Console::write(const char *text) { write(text, strlen(text)); }

void Console::write(const char *data, size_t length) {
  uart_->write(data, length);
}

void Console::print(const char *format, ...) {
  char message[160];
  va_list args;
  va_start(args, format);
  const int written = vsnprintf(message, sizeof(message), format, args);
  va_end(args);
  if (written > 0)
    write(message, static_cast<size_t>(written) < sizeof(message)
                       ? static_cast<size_t>(written)
                       : sizeof(message) - 1);
}
