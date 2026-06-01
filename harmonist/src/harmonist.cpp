#include <app.h>
#include <harmonist.h>

extern "C" {
#include "stm32h7xx_nucleo.h"
}

volatile uint8_t command_state;
extern UART_HandleTypeDef hcom_uart[COMn];
// Setup the UART for CLI
extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance == USART3) {
    Harmonist::instance().uart3_.rx();
  }
}

void Harmonist::process() {
  for (auto *driver : drivers_) {
    driver->process();
  }
}
void Harmonist::init() {
  command_state = 0;
  uart3_.init(&hcom_uart[COM1]);
  dma_driver_.init();
  drivers_.emplace_back(&uart3_);
  drivers_.emplace_back(&dma_driver_);
}

extern "C" void harmonist_init() { Harmonist::instance().init(); }
extern "C" void harmonist_process() { Harmonist::instance().process(); }
