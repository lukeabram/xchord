#pragma once
#include "arm_math.h"
#include <dma.h>
#include <stepper.h>
#include <subsystem.h>
#include <utility>

constexpr size_t kFftLength = 2048;

// Updated after every completed RX half-buffer FFT and read by the CLI.
extern volatile size_t latest_fft_bin;
extern volatile float32_t latest_fft_frequency_hz;
extern volatile bool latest_fft_result_ready;

class Microphone : public I_Subsystem {

public:
  Microphone() = default;
  void init() override;
  void process() override;

private:
  size_t find_max_bucket();
  std::pair<size_t, float32_t> interpolate();
  float32_t fft_output_[kFftLength];
  float32_t fft_input_[kFftLength];
  Stepper stepper_driver_;
  uint32_t peak_frequency_hz_;
  uint32_t old_peak_hz_;
  arm_rfft_fast_instance_f32 fft;
  Direction dir_ = Direction::LEFT;
};
