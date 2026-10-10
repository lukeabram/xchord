#include "stepper.h"
#include "main.h"

// Set all pins to LOW (RESET)
void Stepper::init() {
  HAL_GPIO_WritePin(Step_GPIO_Port, Step_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(Dir_GPIO_Port, Dir_Pin, GPIO_PIN_RESET);
}

void Stepper::process() {}

void Stepper::step(Direction dir) {
  HAL_GPIO_WritePin(Dir_GPIO_Port, Dir_Pin,
                    dir == Direction::LEFT ? GPIO_PIN_RESET : GPIO_PIN_SET);
  HAL_GPIO_WritePin(Step_GPIO_Port, Step_Pin, GPIO_PIN_SET);
  HAL_Delay(3);
  HAL_GPIO_WritePin(Step_GPIO_Port, Step_Pin, GPIO_PIN_RESET);
}
