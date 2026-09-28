
#include <etl/array.h>
#include <etl/span.h>

class RingBuffer {
public:
  void push(uint8_t byte) {
    buffer_[tail_] = byte;
    tail_++;
  }

  void pop() {
    if (tail_ > 0) {
      tail_--;
    }
  }

  uint8_t size() const { return tail_; }
  etl::span<uint8_t> value() { return {buffer_.data(), tail_}; }

  void reset() { tail_ = 0; }

private:
  etl::array<uint8_t, 256> buffer_;
  uint8_t tail_ = 0;
};
