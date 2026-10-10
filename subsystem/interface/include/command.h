#pragma once

#include <cstdint>

enum class Command : uint8_t { NONE, FREQUENCY, STEP, CENTER, GOTO };

extern volatile Command command_state;
extern volatile int32_t steps;
extern volatile int32_t target_position;
