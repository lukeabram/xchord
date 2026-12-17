#pragma once

#include <cstddef>
#include <cstdint>
#include <driver.h>
#include <stm32h7xx_hal.h>

// Samples per DMA half-buffer. Matches the I2S mic block length so the tuner
// FFT size is the same for either microphone.
constexpr size_t kAdcBlockSamples = 2048;
constexpr size_t kAdcBufferSamples = 2 * kAdcBlockSamples;

// Exact: the 240 MHz TIM6 kernel clock divided by 5000 (TIM6 ARR = 4999 in
// the .ioc; keep in sync).
constexpr uint32_t kAdcSampleRateHz = 48000;

// Timer-triggered, DMA-driven capture from one ADC channel (ADC1, the channel
// configured in CubeMX: PB1 / ADC1_INP5).
//
// TIM6 TRGO (update event) fires at kAdcSampleRateHz and starts one 16-bit
// conversion. DMA1_Stream1 moves each result into a circular buffer of
// kAdcBufferSamples half-words. The half and full transfer interrupts mark one
// half as ready while the DMA fills the other half.
//
// The buffer is in AXI SRAM (the .dma_buffer section), outside the MPU's
// non-cacheable window. Readers must invalidate D-cache over a block before
// reading it (see invalidate_block()).
//
// All ADC1 and TIM6 configuration lives in the .ioc (MX_ADC1_Init and
// MX_TIM6_Init). init() only calibrates, starts DMA and starts the timer.
// The piezo's high source impedance needs the 64.5-cycle sampling time set
// there; keep it.
class AdcDriver : public I_Driver {
public:
  AdcDriver() = default;
  void init(ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim);
  void process() override {}

  // Returns the most recently completed half-buffer, or nullptr if none is
  // ready since the last take_block(). Main loop only.
  const volatile uint16_t *take_block();
  static void invalidate_block(const volatile uint16_t *block);

  // HAL callback hooks, interrupt context.
  void on_half_complete();
  void on_complete();

private:
  void start_trigger_timer();

  ADC_HandleTypeDef *hadc_ = nullptr;
  TIM_HandleTypeDef *htim_ = nullptr;
  const volatile uint16_t *volatile ready_block_ = nullptr;
};
