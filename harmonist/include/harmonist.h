#include "command.h"
#include <dma.h>
#include <driver.h>
#include <etl/vector.h>
#include <microphone.h>
#include <motor.h>
#include <cli.h>
#include <stm32h7xx_hal.h>
#include <uart_driver.h>

class Harmonist {
public:
  static Harmonist &instance() {
    static Harmonist instance;
    return instance;
  }
  void init();
  void process();

  UARTDriver uart3_;
  CLI cli_{&uart3_};
  DMADriver dma_driver_;
  Microphone microphone_;
  Motor motor_;

private:
  etl::vector<I_Driver *, 2> drivers_{};
  etl::vector<I_Subsystem *, 3> subsystems_{};
  Harmonist() = default;
  Harmonist(const Harmonist &) = delete;
  Harmonist &operator=(const Harmonist &) = delete;
  Harmonist(Harmonist &&) = delete;
  Harmonist &operator=(Harmonist &&) = delete;
  void run();
};
