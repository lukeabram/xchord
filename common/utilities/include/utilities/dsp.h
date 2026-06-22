#pragma once
#include <cmath>
#include <cstdint>
#include <etl/span.h>

namespace DSP {
constexpr uint32_t kSampleRateHz = 48000;
constexpr uint16_t kFftSize = 2048;
constexpr float kPi = 3.14159265358979323846f;

constexpr int32_t decode_signed_24bit_sample(uint32_t sample) {
  sample &= 0x00FFFFFFu;
  if ((sample & 0x00800000u) != 0U) {
    return static_cast<int32_t>(sample | 0xFF000000u);
  }

  return static_cast<int32_t>(sample);
}

constexpr void bit_reverse(etl::span<float> real, etl::span<float> imag) {
  if (imag.size() != kFftSize) {
    return;
  }
  uint16_t j = 0;
  for (uint16_t i = 1; i < kFftSize; i++) {
    uint16_t bit = kFftSize >> 1;
    while ((j & bit) != 0U) {
      j ^= bit;
      bit >>= 1;
    }
    j ^= bit;

    if (i < j) {
      const float temp_real = real[i];
      const float temp_imag = imag[i];
      real[i] = real[j];
      imag[i] = imag[j];
      real[j] = temp_real;
      imag[j] = temp_imag;
    }
  }
}

constexpr void fft(etl::span<float> real, etl::span<float> imag) {
  if (imag.size() != kFftSize) {
    return;
  }
  bit_reverse(real, imag);

  for (uint16_t len = 2; len <= kFftSize; len <<= 1) {
    const float angle = -2.0f * kPi / static_cast<float>(len);
    const float wlen_real = cosf(angle);
    const float wlen_imag = sinf(angle);

    for (uint16_t i = 0; i < kFftSize; i += len) {
      float w_real = 1.0f;
      float w_imag = 0.0f;
      for (uint16_t j = 0; j < (len / 2); j++) {
        const uint16_t even_index = i + j;
        const uint16_t odd_index = even_index + (len / 2);
        const float odd_real =
            (real[odd_index] * w_real) - (imag[odd_index] * w_imag);
        const float odd_imag =
            (real[odd_index] * w_imag) + (imag[odd_index] * w_real);

        real[odd_index] = real[even_index] - odd_real;
        imag[odd_index] = imag[even_index] - odd_imag;
        real[even_index] += odd_real;
        imag[even_index] += odd_imag;

        const float next_w_real = (w_real * wlen_real) - (w_imag * wlen_imag);
        w_imag = (w_real * wlen_imag) + (w_imag * wlen_real);
        w_real = next_w_real;
      }
    }
  }
}

inline uint32_t strongest_frequency_hz(etl::span<uint32_t> dma_buffer) {
  etl::array<float, kFftSize> real;
  etl::array<float, kFftSize> imag;
  int64_t dc_sum = 0;

  for (uint32_t i = 0; i < kFftSize; i++) {
    dc_sum += decode_signed_24bit_sample(dma_buffer[(i * 2)]);
  }

  const float dc_offset =
      static_cast<float>(dc_sum) / static_cast<float>(kFftSize);
  for (uint32_t i = 0; i < kFftSize; i++) {
    const float sample =
        static_cast<float>(decode_signed_24bit_sample(dma_buffer[(i * 2)]));
    real[i] = sample - dc_offset;
    imag[i] = 0.0f;
  }

  fft(real, imag);

  uint32_t max_bin = 1;
  float max_magnitude = 0.0f;
  for (uint32_t bin = 1; bin < (kFftSize / 2); bin++) {
    const float magnitude = (real[bin] * real[bin]) + (imag[bin] * imag[bin]);
    if (magnitude > max_magnitude) {
      max_magnitude = magnitude;
      max_bin = bin;
    }
  }

  return (static_cast<uint32_t>(max_bin) * kSampleRateHz) / kFftSize;
}
} // namespace DSP
