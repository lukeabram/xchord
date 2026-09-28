#include "driver.h"
#include "main.h"

enum class Direction : uint8_t { LEFT, RIGHT };

class Stepper : public I_Driver {
public:
  Stepper() = default;
  void init();
  void process() override;

  void step(Direction dir);
};
