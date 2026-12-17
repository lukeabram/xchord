// This utility is in charge of knowing any relevant physics/music formulas to
// allow the tuner subsystem to properly tune the strings

#pragma once
#include <math.h>
#include <stddef.h>

inline float freqToTension(float freq) {
  // Uses a formula of f = sqrt(100*T)
  return (freq * freq) / 100.0f;
}

inline int stepsToTargetFreq(float curFreq, float targetFreq) {
  // Uses a formula of f = sqrt(100*T)
  float curTension = freqToTension(curFreq);
  float targetTension = freqToTension(targetFreq);
  int steps = static_cast<int>(100.0 * (targetTension - curTension) / 90.15f);

  // Increasing tension requires more steps than lowering it
  if (steps > 0) {
    steps *= 1.15;
  } else {
    steps *= 0.85;
  }

  return steps;
}
