#pragma once

#include <cstddef>
#include <cstdint>

// Turns terminal keystrokes into lines, one byte at a time. It echoes what is
// typed, handles backspace and DEL, treats CR, LF or CRLF as one Enter,
// cancels the line on Ctrl-C, and skips the escape sequences arrow keys send.
// It has no HAL dependency, so it can be tested on the host.
//
// Capacity includes the terminating NUL.
template <size_t Capacity> class LineEditor {
  static_assert(Capacity > 1, "Capacity must hold at least one character");

public:
  enum class Event : uint8_t {
    NONE,     // keep feeding
    LINE,     // line() holds a completed line
    CANCEL,   // Ctrl-C: the line was discarded
    TOO_LONG, // Enter after more than Capacity - 1 characters; discarded
  };

  // Feeds one received byte. Echo is any callable taking
  // (const char *data, size_t length); it is called with what the terminal
  // should show.
  template <typename Echo> Event feed(uint8_t byte, Echo &&echo) {
    if (escape_ != Escape::NONE) {
      skip_escape(byte);
      return Event::NONE;
    }
    const bool after_cr = previous_was_cr_;
    previous_was_cr_ = byte == '\r';

    switch (byte) {
    case '\n':
      // Terminals commonly send CRLF for Enter; the CR already ended the line.
      if (after_cr)
        return Event::NONE;
      [[fallthrough]];
    case '\r': {
      echo("\r\n", 2);
      line_[length_] = '\0';
      const bool too_long = too_long_;
      length_ = 0;
      too_long_ = false;
      return too_long ? Event::TOO_LONG : Event::LINE;
    }
    case '\b':
    case 0x7F:
      if (length_ > 0) {
        --length_;
        echo("\b \b", 3);
      }
      return Event::NONE;
    case 0x03: // Ctrl-C
      echo("^C\r\n", 4);
      length_ = 0;
      too_long_ = false;
      return Event::CANCEL;
    case 0x1B: // ESC
      escape_ = Escape::START;
      return Event::NONE;
    default:
      break;
    }

    if (byte < 0x20 || byte > 0x7E)
      return Event::NONE;
    if (length_ < Capacity - 1) {
      line_[length_] = static_cast<char>(byte);
      echo(&line_[length_], 1);
      ++length_;
    } else {
      too_long_ = true;
    }
    return Event::NONE;
  }

  // The line completed by the last feed() that returned LINE, NUL-terminated
  // and writable. Valid until the next feed().
  char *line() { return line_; }

  static constexpr size_t max_length() { return Capacity - 1; }

private:
  enum class Escape : uint8_t { NONE, START, CSI, SS3 };

  // Arrow and function keys send ESC [ <params> <final> or ESC O <final>.
  void skip_escape(uint8_t byte) {
    switch (escape_) {
    case Escape::START:
      escape_ = byte == '['   ? Escape::CSI
                : byte == 'O' ? Escape::SS3
                              : Escape::NONE;
      break;
    case Escape::CSI:
      // Parameter bytes are 0x20-0x3F; a final byte 0x40-0x7E ends it.
      if (byte < 0x20 || byte >= 0x40)
        escape_ = Escape::NONE;
      break;
    default:
      escape_ = Escape::NONE;
      break;
    }
  }

  char line_[Capacity]{};
  size_t length_ = 0;
  bool too_long_ = false;
  bool previous_was_cr_ = false;
  Escape escape_ = Escape::NONE;
};
