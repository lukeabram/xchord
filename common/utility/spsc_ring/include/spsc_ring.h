#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

// Lock-free byte queue for exactly one producer and one consumer, where one
// side may be an interrupt handler. N must be a power of two.
template <size_t N> class SpscRing {
  static_assert(N > 0 && (N & (N - 1)) == 0, "N must be a power of two");

public:
  // Producer side.
  bool push(uint8_t byte) {
    const size_t head = head_.load(std::memory_order_relaxed);
    if (head - tail_.load(std::memory_order_acquire) == N)
      return false;
    buffer_[head & (N - 1)] = byte;
    head_.store(head + 1, std::memory_order_release);
    return true;
  }

  // Producer side. Queues as much of data as fits and returns how much.
  size_t push(const uint8_t *data, size_t length) {
    const size_t head = head_.load(std::memory_order_relaxed);
    const size_t space = N - (head - tail_.load(std::memory_order_acquire));
    const size_t count = length < space ? length : space;
    for (size_t i = 0; i < count; ++i)
      buffer_[(head + i) & (N - 1)] = data[i];
    head_.store(head + count, std::memory_order_release);
    return count;
  }

  // Consumer side.
  bool pop(uint8_t &byte) {
    const size_t tail = tail_.load(std::memory_order_relaxed);
    if (tail == head_.load(std::memory_order_acquire))
      return false;
    byte = buffer_[tail & (N - 1)];
    tail_.store(tail + 1, std::memory_order_release);
    return true;
  }

  // Consumer side. Points data at the oldest queued bytes and returns how
  // many of them are contiguous in memory. They stay queued until consume().
  size_t peek(const uint8_t *&data) const {
    const size_t tail = tail_.load(std::memory_order_relaxed);
    const size_t queued = head_.load(std::memory_order_acquire) - tail;
    const size_t offset = tail & (N - 1);
    data = &buffer_[offset];
    return queued < N - offset ? queued : N - offset;
  }

  // Consumer side. Releases count bytes returned by peek().
  void consume(size_t count) {
    tail_.store(tail_.load(std::memory_order_relaxed) + count,
                std::memory_order_release);
  }

private:
  uint8_t buffer_[N]{};
  // Free-running counters; only their difference and low bits are used.
  std::atomic<size_t> head_{0};
  std::atomic<size_t> tail_{0};
};
