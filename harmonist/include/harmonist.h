#include <dma.h>
#include <driver.h>
#include <etl/vector.h>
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
  DMADriver dma_driver_;

private:
  etl::vector<I_Driver *, 1> drivers_{};

  Harmonist() = default;
  Harmonist(const Harmonist &) = delete;
  Harmonist &operator=(const Harmonist &) = delete;
  Harmonist(Harmonist &&) = delete;
  Harmonist &operator=(Harmonist &&) = delete;
  void run();
};
