#include <cstdio>
#include <piezo_microphone.h>

void PiezoMicrophone::init() { printf("Piezo Microphone LRU Initialized\r\n"); }

void PiezoMicrophone::process() {
  const volatile uint16_t *block = adc_->take_block();
  if (block == nullptr) {
    return;
  }
  AdcDriver::invalidate_block(block);
  for (size_t i = 0; i < kPiezoBlockFrames; ++i) {
    samples_[i] = static_cast<int32_t>(block[i]) - 32768;
  }
  ++seq_;
}
