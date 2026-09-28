#pragma once
#include "arm_math.h"
#include <dma.h>
#include <stepper.h>
#include <subsystem.h>

constexpr size_t kFftLength = 1024;

extern volatile Command command_state;
class Microphone : public I_Subsystem {

public:
  Microphone() = default;
  void init() override;
  void process() override;

private:
  size_t find_max_bucket();
  float32_t fft_output_[kFftLength];
  float32_t fft_input_[kFftLength];
  Stepper stepper_driver_;
  uint32_t peak_frequency_hz_;
  uint32_t old_peak_hz_;
  arm_rfft_fast_instance_f32 fft;
  Direction dir_ = Direction::LEFT;
};
