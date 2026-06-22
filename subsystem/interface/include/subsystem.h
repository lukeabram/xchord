#pragma once

class I_Subsystem {
public:
  virtual void init() = 0;
  virtual void process() = 0;
  virtual ~I_Subsystem() = default;
};
