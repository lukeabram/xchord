#include <dma.h>

extern volatile uint8_t command_state;
extern I2S_HandleTypeDef hi2s1;

void DMADriver::init() {
  HAL_I2S_Receive_DMA(&hi2s1, dma_buffer_.data(), 1024);
}

void DMADriver::process() {
  if (command_state == 1) {
    for (int i = 0; i < 16; i++) {
      printf("%08x\n", dma_buffer_[i]);
    }
    command_state = 0;
  }
}