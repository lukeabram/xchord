#pragma once
#include <dma.h>
#include <subsystem.h>
#include <utilities/dsp.h>

extern volatile uint8_t command_state;
class Microphone : public I_Subsystem {

public:
  void init() override;
  void process() override;

private:
  uint32_t peak_frequency_hz_;
  uint32_t old_peak_hz_;
};
