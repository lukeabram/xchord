// The harmonist acts as a master conductor that is orchestrating at a super
// granular level.

#include <app.h>
#include <cli_commands.h>
#include <harmonist.h>

extern "C" {
#include "stm32h7xx_nucleo.h"
}

void perf_timer_init() {
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

extern UART_HandleTypeDef hcom_uart[COMn];
extern UART_HandleTypeDef huart4;
extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim6;

// ADC1 DMA half/full transfer: one half of the piezo capture buffer is ready.
extern "C" void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc) {
  if (hadc->Instance == ADC1)
    Harmonist::instance().adc_driver_.on_half_complete();
}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
  if (hadc->Instance == ADC1)
    Harmonist::instance().adc_driver_.on_complete();
}

// Route UART interrupts to the driver that owns each UART: USART3 is the
// console, UART4 the TMC2209 bus.
extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance == USART3)
    Harmonist::instance().uart3_.on_rx_complete();
  else if (huart->Instance == UART4)
    Harmonist::instance().tmc_.on_rx_complete();
}

extern "C" void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance == USART3)
    Harmonist::instance().uart3_.on_tx_complete();
  else if (huart->Instance == UART4)
    Harmonist::instance().tmc_.on_tx_complete();
}

extern "C" void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance == USART3)
    Harmonist::instance().uart3_.on_error();
  else if (huart->Instance == UART4)
    Harmonist::instance().tmc_.on_error();
}

void Harmonist::process() {
  for (auto *driver : drivers_) {
    driver->process();
  }
  for (auto *subsystem : subsystems_) {
    subsystem->process();
  }
  for (auto *lru : lrus_) {
    lru->process();
  }
}

void Harmonist::init() {
  printf("Initializing harmonist\r\n");
  uart_irq_init();
  uart3_.init(&hcom_uart[COM1]);
  dma_driver_.init();
  adc_driver_.init(&hadc1, &htim6);
  tmc_.init(&huart4);
  plucker_.init();
  drivers_.emplace_back(&uart3_);
  drivers_.emplace_back(&dma_driver_);
  drivers_.emplace_back(&adc_driver_);
  drivers_.emplace_back(&plucker_);
  cli_.add_commands(tuner_commands(tuner_));
  cli_.add_commands(motor_commands(motor_));
  cli_.add_commands(tmc_shell_.root_commands());
  cli_.add_shell(&tmc_shell_);
  cli_.init();
  tuner_.init();
  microphone_.init();
  piezo_microphone_.init();
  motor_.init();
  subsystems_.emplace_back(&cli_);
  subsystems_.emplace_back(&tuner_);
  lrus_.emplace_back(&microphone_);
  lrus_.emplace_back(&piezo_microphone_);
  lrus_.emplace_back(&motor_);
  perf_timer_init();
}

// printf output goes through the console UART's TX queue, so it never blocks
// and stays in order with CLI output. Main loop only: never printf from an
// interrupt.
extern "C" int _write(int, char *ptr, int len) {
  Harmonist::instance().uart3_.write(ptr, static_cast<size_t>(len));
  return len;
}

extern "C" void harmonist_init() { Harmonist::instance().init(); }
extern "C" void harmonist_process() { Harmonist::instance().process(); }
