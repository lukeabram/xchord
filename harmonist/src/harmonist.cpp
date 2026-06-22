#include <app.h>
#include <harmonist.h>

extern "C" {
#include "stm32h7xx_nucleo.h"
}

volatile uint8_t command_state __attribute__((section(".data"))) = 0;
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
  for (auto *subsystem : subsystems_) {
    subsystem->process();
  }
}
void Harmonist::init() {
  printf("Initializing harmonist\r\n");
  printf("writer: %p\r\n", &command_state);
  command_state = 0;
  uart3_.init(&hcom_uart[COM1]);
  dma_driver_.init();
  drivers_.emplace_back(&uart3_);
  drivers_.emplace_back(&dma_driver_);
  subsystems_.emplace_back(&microphone_);
}

extern "C" int _write(int file, char *ptr, int len) {
  HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)ptr, len, HAL_MAX_DELAY);
  return len;
}

extern "C" void harmonist_init() { Harmonist::instance().init(); }
extern "C" void harmonist_process() { Harmonist::instance().process(); }
