#pragma once

#include <cstddef>
#include <cstdint>
#include <dma.h>
#include <etl/array.h>
#include <lru.h>
#include <mic_block.h>

// Frames per DMA half-buffer: 4096 words at 2 I2S slots per frame.
constexpr size_t kMicBlockFrames = kDmaBufferLength / 4;

// latest_block() samples are signed 24-bit values from the left I2S slot.

class Microphone : public I_LRU {
public:
  Microphone() = default;
  void init() override;
  void process() override;

  MicBlock latest_block() const {
    return {{samples_.data(), samples_.size()}, seq_};
  }

private:
  etl::array<int32_t, kMicBlockFrames> samples_{};
  uint32_t seq_ = 0;
};
