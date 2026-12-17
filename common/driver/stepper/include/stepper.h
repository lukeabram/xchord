#include "main.h"

enum class Direction : uint8_t { LEFT, RIGHT };

class Stepper {
public:
  Stepper() = default;
  void init();

  void step(Direction dir);
};
