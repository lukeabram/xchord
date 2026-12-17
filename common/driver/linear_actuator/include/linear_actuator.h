#pragma once

#include <cstdint>
#include <driver.h>
#include <stm32h7xx_hal.h>

// Push-type linear actuator (solenoid) switched by one GPIO output. Driving
// the pin high extends the plunger; driving it low lets the spring retract it.
// Pin setup (push-pull output, starts low) is done by CubeMX in MX_GPIO_Init.
//
// Non-blocking: pulse() starts a stroke and process() ends it, so the main loop
// keeps running while the plunger is out.
class LinearActuator : public I_Driver {
public:
  LinearActuator(GPIO_TypeDef *port, uint16_t pin) : port_(port), pin_(pin) {}
  void init();
  void process() override;

  // Extend for extend_ms, then retract. Returns false (and does nothing) if a
  // stroke or its retract time is still in progress.
  bool pulse(uint32_t extend_ms);

  // True from pulse() until the plunger has had time to fully retract.
  bool busy() const { return state_ != State::IDLE; }

  // Diagnostics: the state machine's view, and what the pin really is.
  const char *state_name() const;
  bool output_latched() const { return (port_->ODR & pin_) != 0; }
  bool pin_level() const { return (port_->IDR & pin_) != 0; }
  uint32_t ms_in_state() const { return HAL_GetTick() - state_start_ms_; }

private:
  enum class State : uint8_t { IDLE, EXTENDED, RETRACTING };

  void set_output(bool on);

  GPIO_TypeDef *port_;
  uint16_t pin_;
  State state_ = State::IDLE;
  uint32_t state_start_ms_ = 0;
  uint32_t extend_ms_ = 0;
};
