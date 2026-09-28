#include "command.h"
#include <cstdint>
#include <microphone.h>

void Microphone::init() {
  arm_rfft_fast_init_f32(&fft, kFftLength);
  stepper_driver_.init();
  printf("Microphone Subsystem Initialized\r\n");
}

size_t Microphone::find_max_bucket() {
  float32_t max_mag_squared = 0.0f;
  size_t k = 0;
  for (size_t i = 1; i < kFftLength / 2; ++i) {
    float32_t real = fft_output_[2 * i];
    float32_t imag = fft_output_[2 * i + 1];
    float32_t magnitude_squared = real * real + imag * imag;
    if (magnitude_squared > max_mag_squared) {
      max_mag_squared = magnitude_squared;
      k = i;
    }
  }
  return k;
}

void Microphone::process() {

  stepper_driver_.step(dir_);
  HAL_Delay(2);
  if (command_state == Command::FREQUENCY && block_ready) {
    volatile uint32_t *capture_block = block;
    block_ready = false;
    for (size_t i = 0; i < kFftLength; ++i) {
      int32_t left = static_cast<int32_t>(capture_block[2 * i]) >> 8;
      int32_t right = static_cast<int32_t>(capture_block[2 * i + 1]) >> 8;
      fft_input_[i] =
          (static_cast<float32_t>(left) + static_cast<float32_t>(right)) /
          16777216.0f;
    }
    uint32_t start = DWT->CYCCNT;
    arm_rfft_fast_f32(&fft, fft_input_, fft_output_, 0);
    uint32_t end = DWT->CYCCNT;
    uint32_t time = end - start;

    size_t k = find_max_bucket();
    command_state = Command::NONE;
    printf("FFT peak: %lu Hz (bin %lu), in %lu cycles\r\n",
           static_cast<unsigned long>(k * 48000 / kFftLength),
           static_cast<unsigned long>(k), static_cast<unsigned long>(time));
    dir_ = dir_ == Direction::LEFT ? Direction::RIGHT : Direction::LEFT;
  }
}
