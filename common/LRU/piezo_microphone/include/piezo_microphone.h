#pragma once

#include <adc_driver.h>
#include <cstddef>
#include <cstdint>
#include <etl/array.h>
#include <lru.h>
#include <mic_block.h>

constexpr size_t kPiezoBlockFrames = kAdcBlockSamples;
constexpr float kPiezoSampleRate = static_cast<float>(kAdcSampleRateHz);

// Analog piezo microphone on ADC1. Same block interface as Microphone, but
// latest_block() samples are signed 16-bit values: the raw unsigned ADC
// reading minus mid-scale (32768), so a piezo biased at VREF/2 sits at zero.
class PiezoMicrophone : public I_LRU {
public:
  explicit PiezoMicrophone(AdcDriver *adc) : adc_(adc) {}
  void init() override;
  void process() override;

  MicBlock latest_block() const {
    return {{samples_.data(), samples_.size()}, seq_};
  }

private:
  AdcDriver *adc_;
  etl::array<int32_t, kPiezoBlockFrames> samples_{};
  uint32_t seq_ = 0;
};
