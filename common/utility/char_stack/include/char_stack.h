#include <cstddef>
#include <cstdint>
#include <etl/array.h>
#include <etl/span.h>

class CharStack {
public:
  void push(uint8_t byte) {
    if (tail_ < buffer_.size())
      buffer_[tail_++] = byte;
  }

  bool pop() {
    if (tail_ > 0) {
      tail_--;
      return true;
    }
    return false;
  }

  size_t size() const { return tail_; }
  etl::span<uint8_t> value() { return {buffer_.data(), tail_}; }

  void reset() { tail_ = 0; }

private:
  etl::array<uint8_t, 256> buffer_;
  size_t tail_ = 0;
};
