#include <microphone.h>

void Microphone::init() { printf("Microphone LRU Initialized\r\n"); }

void Microphone::process() {
  if (block_ready) {
    volatile uint32_t *capture_block = block;
    // One block is kMicBlockFrames frames of 2 32-bit slots each. Invalidate
    // the whole half-buffer before reading it.
    SCB_InvalidateDCache_by_Addr((uint32_t *)capture_block,
                                 kMicBlockFrames * 2 * sizeof(uint32_t));
    block_ready = false;
    for (size_t i = 0; i < kMicBlockFrames; ++i) {
      // I2S still transfers left and right slots for a mono source. Use the
      // left slot only; the 24-bit sample is left-aligned in the 32-bit word.
      samples_[i] = static_cast<int32_t>(capture_block[2 * i]) >> 8;
    }
    ++seq_;
  }
}
