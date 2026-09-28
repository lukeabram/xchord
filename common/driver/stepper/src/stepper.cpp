#include "stepper.h"
#include "main.h"

// Set all pins to LOW (RESET)
void Stepper::init() {
  HAL_GPIO_WritePin(Stepper_1_GPIO_Port, Stepper_1_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(Stepper_2_GPIO_Port, Stepper_2_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(Stepper_3_GPIO_Port, Stepper_3_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(Stepper_4_GPIO_Port, Stepper_4_Pin, GPIO_PIN_RESET);
}

void Stepper::process() {}

void Stepper::step(Direction dir) {
  static uint8_t state = 0;

  state = dir == Direction::LEFT ? (state + 1) % 4 : (state + 3) % 4;
  switch (state) {
  case 0:
    HAL_GPIO_WritePin(Stepper_4_GPIO_Port, Stepper_4_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_2_GPIO_Port, Stepper_2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_1_GPIO_Port, Stepper_1_Pin, GPIO_PIN_SET);
    break;
  case 1:
    HAL_GPIO_WritePin(Stepper_1_GPIO_Port, Stepper_1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_3_GPIO_Port, Stepper_3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_2_GPIO_Port, Stepper_2_Pin, GPIO_PIN_SET);
    break;
  case 2:
    HAL_GPIO_WritePin(Stepper_2_GPIO_Port, Stepper_2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_4_GPIO_Port, Stepper_4_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_3_GPIO_Port, Stepper_3_Pin, GPIO_PIN_SET);
    break;
  case 3:
    HAL_GPIO_WritePin(Stepper_3_GPIO_Port, Stepper_3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_1_GPIO_Port, Stepper_1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Stepper_4_GPIO_Port, Stepper_4_Pin, GPIO_PIN_SET);
    break;
  default:
    break;
  }
}
