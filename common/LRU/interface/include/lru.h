#pragma once

// A line replaceable unit: a self-contained piece of the instrument (motor,
// microphone, ...) that Harmonist initialises once and services every loop.
class I_LRU {
public:
  virtual void init() = 0;
  virtual void process() = 0;
  virtual ~I_LRU() = default;
};
