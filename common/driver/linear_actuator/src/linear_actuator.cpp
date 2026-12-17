#include <linear_actuator.h>

namespace {
// Time for the spring to pull the plunger fully back after the coil is
// released, so back-to-back pulses always start from the rest position.
constexpr uint32_t kRetractMs = 100;
// Upper bound on a single stroke, to keep the coil from overheating.
constexpr uint32_t kMaxExtendMs = 500;
} // namespace

void LinearActuator::init() {
  set_output(false);
  state_ = State::IDLE;
}

bool LinearActuator::pulse(uint32_t extend_ms) {
  if (busy() || extend_ms == 0)
    return false;
  extend_ms_ = extend_ms < kMaxExtendMs ? extend_ms : kMaxExtendMs;
  state_start_ms_ = HAL_GetTick();
  set_output(true);
  state_ = State::EXTENDED;
  return true;
}

void LinearActuator::process() {
  const uint32_t elapsed = HAL_GetTick() - state_start_ms_;
  switch (state_) {
  case State::IDLE:
    break;
  case State::EXTENDED:
    if (elapsed >= extend_ms_) {
      set_output(false);
      state_start_ms_ = HAL_GetTick();
      state_ = State::RETRACTING;
    }
    break;
  case State::RETRACTING:
    if (elapsed >= kRetractMs)
      state_ = State::IDLE;
    break;
  }
}

void LinearActuator::set_output(bool on) {
  HAL_GPIO_WritePin(port_, pin_, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

const char *LinearActuator::state_name() const {
  switch (state_) {
  case State::IDLE:
    return "idle";
  case State::EXTENDED:
    return "extended";
  case State::RETRACTING:
    return "retracting";
  }
  return "?";
}
