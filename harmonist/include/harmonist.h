#pragma once

#include <adc_driver.h>
#include <cli.h>
#include <dma.h>
#include <driver.h>
#include <etl/vector.h>
#include <linear_actuator.h>
#include <main.h>
#include <microphone.h>
#include <motor.h>
#include <piezo_microphone.h>
#include <stm32h7xx_hal.h>
#include <tmc2209.h>
#include <tmc_shell.h>
#include <tuner.h>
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
  DMADriver dma_driver_;
  AdcDriver adc_driver_;
  TMC2209 tmc_;
  Microphone microphone_;
  PiezoMicrophone piezo_microphone_{&adc_driver_};
  // Plucks the string. The Pluck pin is set up as a push-pull output in
  // MX_GPIO_Init.
  LinearActuator plucker_{Pluck_GPIO_Port, Pluck_Pin};
  Motor motor_;
  Tuner tuner_{&piezo_microphone_, &motor_, &plucker_};
  TmcShell tmc_shell_{&tmc_};
  CLI cli_{&uart3_};

private:
  etl::vector<I_Driver *, 4> drivers_{};
  etl::vector<I_Subsystem *, 2> subsystems_{};
  etl::vector<I_LRU *, 3> lrus_{};
  Harmonist() = default;
  Harmonist(const Harmonist &) = delete;
  Harmonist &operator=(const Harmonist &) = delete;
  Harmonist(Harmonist &&) = delete;
  Harmonist &operator=(Harmonist &&) = delete;
  void run();
};
