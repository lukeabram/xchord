#include <cstdint>
#include <cstdio>
#include <motor.h>

void Motor::init() {
  stepper_driver_.init();
  printf("Motor LRU Initialized\r\n");
}

bool Motor::request(MoveRequest::Kind kind, int32_t value) {
  if (requests_.full())
    return false;
  requests_.push(MoveRequest{kind, value});
  return true;
}

bool Motor::request_steps(int32_t count) {
  return request(MoveRequest::Kind::BY, count);
}

bool Motor::request_goto(int32_t position) {
  return request(MoveRequest::Kind::TO, position);
}

bool Motor::request_zero() { return request(MoveRequest::Kind::ZERO, 0); }

void Motor::process() {
  if (requests_.empty())
    return;
  const MoveRequest move = requests_.front();
  switch (move.kind) {
  case MoveRequest::Kind::BY:
    move_by(move.value);
    break;
  case MoveRequest::Kind::TO:
    move_by(static_cast<int64_t>(move.value) - position_);
    break;
  case MoveRequest::Kind::ZERO:
    position_ = 0;
    printf("Motor position: 0\r\n");
    break;
  }
  // Popped only once done, so busy() stays true for the whole move.
  requests_.pop();
}

// Step `distance` steps (negative = left), tracking position, then report it.
void Motor::move_by(int64_t distance) {
  const Direction dir = distance < 0 ? Direction::LEFT : Direction::RIGHT;
  const int32_t increment = distance < 0 ? -1 : 1;
  for (uint64_t remaining =
           static_cast<uint64_t>(distance < 0 ? -distance : distance);
       remaining > 0; --remaining) {
    stepper_driver_.step(dir);
    position_ += increment;
  }
  printf("Motor position: %li\r\n", position_);
}
