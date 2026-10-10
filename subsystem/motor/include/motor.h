#pragma once

#include <stepper.h>
#include <subsystem.h>

class Motor : public I_Subsystem {
public:
  Motor() = default;
  void init() override;
  void process() override;

private:
  void center();
  Stepper stepper_driver_;
  Direction dir_ = Direction::LEFT;
  int position_ = 0;
};
