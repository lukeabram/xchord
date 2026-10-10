#include "command.h"
#include <motor.h>

void Motor::init() {
  stepper_driver_.init();
  printf("Motor Subsystem Initialized\r\n");
}

void Motor::process() {
  if (command_state == Command::STEP_LEFT) {
    dir_ = Direction::LEFT;
    command_state = Command::NONE;
  } else if (command_state == Command::STEP_RIGHT) {
    dir_ = Direction::RIGHT;
    command_state = Command::NONE;
  } else if (command_state == Command::STEP) {
    // A zero count should never cause a step; clear a stale command.
    while (steps > 0) {
      stepper_driver_.step(dir_);
      position_ += (dir_ == Direction::LEFT) ? -1 : 1;
      --steps;
    }
    command_state = Command::NONE;
    printf("Motor position: %i\r\n", position_);
  } else if (command_state == Command::CENTER) {
    center();
    command_state = Command::NONE;
  }
}

void Motor::center() { position_ = 0; }
