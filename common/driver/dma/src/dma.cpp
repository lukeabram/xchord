#include <cmath>
#include <cstdio>
#include <dma.h>
#include <string.h>

extern I2S_HandleTypeDef hi2s1;
volatile uint32_t *block = nullptr;
volatile bool block_ready = false;

alignas(32) uint32_t dma_buffer[kDmaBufferLength]
    __attribute__((section(".dma_buffer")));

DMA_Stream_TypeDef *rx_dma_stream() {
  return static_cast<DMA_Stream_TypeDef *>(hi2s1.hdmarx->Instance);
}

void DMADriver::init() {
  memset(dma_buffer, 0, sizeof(dma_buffer));
  if (HAL_I2S_Receive_DMA(&hi2s1, (uint16_t *)dma_buffer,
                          kDmaBufferLength * 2) != HAL_OK) {
    printf("I2S DMA start failed: state=%lu error=0x%08lX\r\n",
           static_cast<unsigned long>(hi2s1.State),
           static_cast<unsigned long>(hi2s1.ErrorCode));
  }
  printf("i2s start: buf=%p state=%lu err=0x%08lX CR1=0x%08lX CFG1=0x%08lX "
         "I2SCFGR=0x%08lX DMA_CR=0x%08lX DMA_NDTR=%lu\r\n",
         dma_buffer, static_cast<unsigned long>(hi2s1.State),
         static_cast<unsigned long>(hi2s1.ErrorCode),
         static_cast<unsigned long>(hi2s1.Instance->CR1),
         static_cast<unsigned long>(hi2s1.Instance->CFG1),
         static_cast<unsigned long>(hi2s1.Instance->I2SCFGR),
         static_cast<unsigned long>(rx_dma_stream()->CR),
         static_cast<unsigned long>(rx_dma_stream()->NDTR));
}

void DMADriver::process() {}

etl::span<uint32_t> get_buf() { return {dma_buffer, 1024}; }

void HAL_I2S_RxHalfCpltCallback(I2S_HandleTypeDef *hi2s) {
  if (hi2s->Instance == SPI1) {
    block = dma_buffer;
    block_ready = true;
    //    auto *dma = rx_dma_stream();
    //    printf("HALF NDTR=%lu BUF=%08lX %08lX %08lX\r\n", (unsigned
    //    long)dma->NDTR,
    //           (unsigned long)dma_buffer[0], (unsigned long)dma_buffer[1],
    //           (unsigned long)dma_buffer[2]);
  }
}

void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef *hi2s) {
  if (hi2s->Instance == SPI1) {
    block = &dma_buffer[kDmaBufferLength / 2];
    block_ready = true;
  }
}
