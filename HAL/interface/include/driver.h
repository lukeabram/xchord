#pragma once

class I_Driver {
public:
  virtual void process() = 0;
  virtual ~I_Driver() = default;
};
