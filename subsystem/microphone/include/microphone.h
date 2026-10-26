#pragma once
#include "arm_math.h"
#include <dma.h>
#include <ring_buffer.h>
#include <subsystem.h>
#include <utility>

constexpr size_t kFftLength = 2048;

// Updated after every completed RX half-buffer FFT and read by the CLI.
extern volatile size_t latest_fft_bin;
extern volatile float32_t latest_fft_frequency_hz;
extern volatile uint32_t latest_fft_cycles;
extern volatile bool latest_fft_result_ready;
extern RingBuffer<float32_t, 5> freqs;
// Frequency the string is believed to be at, set by setFreq and updated by
// tune.
extern volatile float32_t current_frequency_hz;

constexpr float kSampleRate = 48000.0f;
constexpr float kBinHz = kSampleRate / kFftLength; // 23.4375

constexpr size_t hz_to_bin_ceil(float hz) {
  return static_cast<size_t>(hz / kBinHz + 0.999999f);
}
constexpr size_t hz_to_bin_floor(float hz) {
  return static_cast<size_t>(hz / kBinHz);
}

void set_frequency(float32_t frequency_hz);
void tune(float32_t target_frequency_hz);

class Microphone : public I_Subsystem {

public:
  Microphone() = default;
  void init() override;
  void process() override;

private:
  size_t find_max_bucket(size_t min, size_t max);
  size_t find_max_bucket();
  std::pair<size_t, float32_t> interpolate();
  float32_t fft_output_[kFftLength];
  float32_t fft_input_[kFftLength];
  arm_rfft_fast_instance_f32 fft;
};
