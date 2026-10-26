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
  return static_cast<int>(100.0 * (targetTension - curTension) / 90.15f);
}