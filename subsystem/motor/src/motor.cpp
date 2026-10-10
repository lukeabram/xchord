#include "command.h"
#include <cstdint>
#include <motor.h>

void Motor::init() {
  stepper_driver_.init();
  printf("Motor Subsystem Initialized\r\n");
}

void Motor::process() {
  if (command_state == Command::STEP) {
    const int32_t count = steps;
    dir_ = count < 0 ? Direction::LEFT : Direction::RIGHT;
    uint32_t remaining = count < 0 ? static_cast<uint32_t>(-static_cast<int64_t>(count))
                                   : static_cast<uint32_t>(count);
    while (remaining-- > 0) {
      stepper_driver_.step(dir_);
      position_ += (dir_ == Direction::LEFT) ? -1 : 1;
    }
    steps = 0;
    command_state = Command::NONE;
    printf("Motor position: %li\r\n", position_);
  } else if (command_state == Command::CENTER) {
    center();
    command_state = Command::NONE;
  } else if (command_state == Command::GOTO) {
    const int32_t target = target_position;
    const int64_t distance = static_cast<int64_t>(target) - position_;
    if (distance != 0) {
      dir_ = distance < 0 ? Direction::LEFT : Direction::RIGHT;
      uint64_t remaining = distance < 0 ? static_cast<uint64_t>(-distance)
                                        : static_cast<uint64_t>(distance);
      while (remaining-- > 0) {
        stepper_driver_.step(dir_);
        position_ += dir_ == Direction::LEFT ? -1 : 1;
      }
    }
    command_state = Command::NONE;
    printf("Motor position: %li\r\n", position_);
  }
}

void Motor::center() { position_ = 0; }
