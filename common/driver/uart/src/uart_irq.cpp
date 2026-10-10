#include <stm32h7xx_hal.h>

extern "C" {
#include "stm32h7xx_nucleo.h"
}

void uart_irq_init() {
  HAL_NVIC_SetPriority(USART3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(USART3_IRQn);
}

extern "C" void USART3_IRQHandler(void) {
  HAL_UART_IRQHandler(&hcom_uart[COM1]);
}
