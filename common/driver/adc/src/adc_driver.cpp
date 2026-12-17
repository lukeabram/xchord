#include <adc_driver.h>
#include <cstdio>
#include <cstring>

namespace {

// .dma_buffer.adc links after the plain .dma_buffer input (see the linker
// script), so the I2S buffer keeps the 32 KB non-cacheable MPU region at
// 0x24000000 and this one lands just past it, in cacheable AXI SRAM.
alignas(32) uint16_t adc_buffer[kAdcBufferSamples]
    __attribute__((section(".dma_buffer.adc")));

static_assert((kAdcBlockSamples * sizeof(uint16_t)) % 32 == 0,
              "ADC blocks must be whole D-cache lines");

} // namespace

void AdcDriver::init(ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim) {
  hadc_ = hadc;
  htim_ = htim;

  memset(adc_buffer, 0, sizeof(adc_buffer));
  // Push the zeros out and drop the lines so no dirty line can later be
  // evicted on top of data the DMA wrote.
  SCB_CleanInvalidateDCache_by_Addr((uint32_t *)adc_buffer, sizeof(adc_buffer));

  // MX_ADC1_Init (from the .ioc) has already configured ADC1: TIM6 TRGO
  // trigger, DMA circular, overrun overwrites, channel 5 at 64.5 cycles.
  if (HAL_ADCEx_Calibration_Start(hadc_, ADC_CALIB_OFFSET_LINEARITY,
                                  ADC_SINGLE_ENDED) != HAL_OK) {
    printf("ADC calibration failed\r\n");
  }

  // Length counts half-word transfers (DMA is half-word to half-word).
  if (HAL_ADC_Start_DMA(hadc_, reinterpret_cast<uint32_t *>(adc_buffer),
                        kAdcBufferSamples) != HAL_OK) {
    printf("ADC DMA start failed: state=0x%08lX err=0x%08lX\r\n",
           static_cast<unsigned long>(hadc_->State),
           static_cast<unsigned long>(hadc_->ErrorCode));
    return;
  }

  // ADC is armed; start the trigger last so no trigger is missed.
  start_trigger_timer();
  printf("ADC start: buf=%p rate=%lu Hz\r\n", adc_buffer,
         static_cast<unsigned long>(kAdcSampleRateHz));
}

// TIM6 is configured by CubeMX (MX_TIM6_Init: PSC 0, ARR 4999, TRGO on
// update), so 240 MHz / 5000 = kAdcSampleRateHz. Just start it.
void AdcDriver::start_trigger_timer() {
  if (HAL_TIM_Base_Start(htim_) != HAL_OK) {
    printf("ADC: TIM6 start failed\r\n");
  }
}

const volatile uint16_t *AdcDriver::take_block() {
  __disable_irq();
  const volatile uint16_t *block = ready_block_;
  ready_block_ = nullptr;
  __enable_irq();
  return block;
}

void AdcDriver::invalidate_block(const volatile uint16_t *block) {
  SCB_InvalidateDCache_by_Addr((uint32_t *)block,
                               kAdcBlockSamples * sizeof(uint16_t));
}

void AdcDriver::on_half_complete() { ready_block_ = adc_buffer; }

void AdcDriver::on_complete() {
  ready_block_ = &adc_buffer[kAdcBlockSamples];
}
