#pragma once

#include <cstdint>

enum class Command : uint8_t { NONE, FREQUENCY, STEP, STEP_LEFT, STEP_RIGHT, CENTER };

extern volatile Command command_state;
extern volatile uint16_t steps;
