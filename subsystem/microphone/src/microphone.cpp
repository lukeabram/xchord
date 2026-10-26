#include <algorithm>
#include <cmath>
#include <command.h>
#include <cstdint>
#include <microphone.h>
#include <musician.h>

namespace {
constexpr float32_t kPi = 3.14159265358979323846f;
}

volatile size_t latest_fft_bin = 0;
volatile float32_t latest_fft_frequency_hz = 0.0f;
volatile uint32_t latest_fft_cycles = 0;
volatile bool latest_fft_result_ready = false;
volatile float32_t current_frequency_hz = 0.0f;
RingBuffer<float32_t, 5> freqs;

float32_t targetFreq = 0.0f;
size_t tuneIterations = 0;

void set_frequency(float32_t frequency_hz) {
  current_frequency_hz = frequency_hz;
  printf("Current frequency: %f Hz\r\n", static_cast<double>(frequency_hz));
}

void tune(float32_t target_frequency_hz) {
  tuneIterations = 5;
  targetFreq = target_frequency_hz;
}

void handleTune() {
  const std::vector<float32_t> samples = freqs.data();
  if (samples.empty()) {
    return;
  }
  // data() is sorted, so the middle element is the median.
  float32_t curFreq = samples[samples.size() / 2];
  steps = std::clamp(stepsToTargetFreq(curFreq, targetFreq), -500, 500);
  printf("Taking %d steps to reach target frequency: %f Hz from current "
         "frequency: %f\r\n",
         steps, static_cast<double>(targetFreq), curFreq);
  command_state = Command::STEP;
  tuneIterations--;
}

void Microphone::init() {
  arm_rfft_fast_init_f32(&fft, kFftLength);
  printf("Microphone Subsystem Initialized\r\n");
}

size_t Microphone::find_max_bucket() {
  return find_max_bucket(1, kFftLength / 2);
}

size_t Microphone::find_max_bucket(size_t min, size_t max) {
  float32_t max_mag_squared = 0.0f;
  size_t k = 0;
  for (size_t i = std::max(min, 1u); i < std::min(max, kFftLength / 2); ++i) {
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

// We want to make the FFT more accurate,
// to do so we find the
std::pair<size_t, float32_t> Microphone::interpolate() {
  const size_t max_bucket =
      find_max_bucket(hz_to_bin_floor(200.0f), hz_to_bin_ceil(500.0f));
  if (max_bucket == 0 || max_bucket >= kFftLength / 2 - 1) {
    return {max_bucket,
            static_cast<float32_t>(max_bucket) * (48000.0f / kFftLength)};
  }

  float32_t weighted_bin_sum = 0.0f;
  float32_t power_sum = 0.0f;
  for (size_t bin = max_bucket - 1; bin <= max_bucket + 1; ++bin) {
    const float32_t real = fft_output_[2 * bin];
    const float32_t imag = fft_output_[2 * bin + 1];
    const float32_t power = real * real + imag * imag;
    weighted_bin_sum += static_cast<float32_t>(bin) * power;
    power_sum += power;
  }

  const float32_t estimated_bin = power_sum > 0.0f
                                      ? weighted_bin_sum / power_sum
                                      : static_cast<float32_t>(max_bucket);
  return {max_bucket, estimated_bin * (48000.0f / kFftLength)};
}

void Microphone::process() {
  if (block_ready) {
    volatile uint32_t *capture_block = block;
    // One FFT block contains 2048 32-bit channel slots at 2 slots per frame.
    // Invalidate the full 4096-word region consumed by this FFT.
    SCB_InvalidateDCache_by_Addr((uint32_t *)capture_block,
                                 kFftLength * 2 * sizeof(uint32_t));
    block_ready = false;
    for (size_t i = 0; i < kFftLength; ++i) {
      // I2S still transfers left and right slots for a mono source. Use the
      // left slot only; averaging slots can attenuate/cancel the mic signal.
      const int32_t sample_word = static_cast<int32_t>(capture_block[2 * i]);
      const float32_t sample =
          static_cast<float32_t>(sample_word >> 8) / 16777216.0f;
      // Reduce spectral leakage so the peak and its neighboring bins describe
      // the tone's main lobe instead of the hard edges of the capture block.
      const float32_t window =
          0.5f - 0.5f * cosf((2.0f * kPi * i) / (kFftLength - 1));
      fft_input_[i] = sample * window;
    }
    const uint32_t fft_start_cycles = DWT->CYCCNT;
    arm_rfft_fast_f32(&fft, fft_input_, fft_output_, 0);
    latest_fft_cycles = DWT->CYCCNT - fft_start_cycles;

    const std::pair<size_t, float32_t> frequency = interpolate();
    latest_fft_bin = frequency.first;
    latest_fft_frequency_hz = frequency.second;
    latest_fft_result_ready = true;
    freqs.insert(frequency.second);
  }
  if (tuneIterations > 0 && steps == 0) {
    printf("%s\r\n", freqs.toString().c_str());
    handleTune();
  }
}
