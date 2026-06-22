#include <cstdint>
#include <microphone.h>

void Microphone::init() { printf("Microphone Subsystem Initialized\r\n"); }

void Microphone::process() {
  if (command_state == 1) {

    peak_frequency_hz_ = DSP::strongest_frequency_hz(dma_buffer);
    // printf("Volume: %lu        \r", dma_buffer[0]);
    printf("fft_peak_hz: %lu      \r",
           static_cast<unsigned long>(peak_frequency_hz_));
  }
}
