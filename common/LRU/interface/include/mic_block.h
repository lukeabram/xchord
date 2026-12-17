#pragma once

#include <cstdint>
#include <etl/span.h>

// One block of microphone audio: signed samples, oldest first. seq counts
// blocks since boot (0 means none yet), so a caller can tell a new block from
// one it has already seen. Sample scale depends on the source (24-bit for the
// I2S MEMS mic, 16-bit for the piezo ADC mic).
struct MicBlock {
  etl::span<const int32_t> samples;
  uint32_t seq;
};
