#pragma once

#include "arm_math.h"
#include <cstddef>
#include <cstdint>
#include <etl/array.h>
#include <linear_actuator.h>
#include <motor.h>
#include <piezo_microphone.h>
#include <subsystem.h>
#include <utility>

constexpr size_t kFftLength = kPiezoBlockFrames;
constexpr size_t kNumStrings = 1;

// What the tuner knows about one string. Only the Tuner writes these.
struct StringState {
  uint8_t id;
  float target_hz;  // 0 until a tune is requested
  float current_hz; // strongest pitch in the latest FFT, updated every block
};

class Tuner : public I_Subsystem {
public:
  Tuner(const PiezoMicrophone *microphone, Motor *motor,
        LinearActuator *plucker)
      : microphone_(microphone), motor_(motor), plucker_(plucker) {}
  void init() override;
  void process() override;

  // Overrides the string's current pitch until the next FFT block (setFreq).
  void set_current(uint8_t id, float hz);
  // Starts tuning the string toward target_hz. Each step plucks the string,
  // measures its pitch, then moves the motor. Runs until a reading is within
  // 1 Hz of the target, or until the re-plucks after a step hear nothing.
  void tune(uint8_t id, float target_hz);
  // Plucks the string once. Returns false if the actuator is still moving.
  bool pluck();

  const StringState &string_state(uint8_t id) const { return strings_[id]; }
  uint32_t fft_cycles() const { return fft_cycles_; }
  uint32_t block_seq() const { return last_seq_; }

  // Diagnostics: the raw block the last FFT ran on, and the strongest pitch
  // in that FFT.
  MicBlock latest_block() const { return microphone_->latest_block(); }
  float peak_hz() { return interpolate().second; }
  const LinearActuator &plucker() const { return *plucker_; }

private:
  // Where an in-flight tune is in its pluck -> listen -> move cycle.
  enum class TunePhase : uint8_t {
    IDLE,   // not tuning
    PLUCK,  // waiting for the motor and actuator to be free, then plucking
    LISTEN, // waiting for a usable pitch reading from the pluck
  };

  // Per-string progress of an in-flight tune.
  struct TuneProgress {
    TunePhase phase;
    size_t plucks_left; // re-plucks allowed before giving up
    size_t
        listen_blocks_left; // blocks to wait for a reading before re-plucking
    bool fresh_reading;  // current_hz is actionable: loud and near acted_hz
    bool have_reference; // acted_hz has been set during this tune
    float acted_hz;      // last pitch a tuning decision was made from
  };

  void run_fft(const MicBlock &block);
  void update_string(uint8_t id);
  void step_toward_target(uint8_t id);
  void advance_tune(uint8_t id);
  void finish_tune(uint8_t id, const char *reason);
  size_t find_max_bucket();
  float32_t peak_magnitude();
  std::pair<size_t, float32_t> interpolate();

  const PiezoMicrophone *microphone_ = nullptr;
  Motor *motor_ = nullptr;
  LinearActuator *plucker_ = nullptr;
  etl::array<StringState, kNumStrings> strings_{{{0, 0.0f, 0.0f}}};
  TuneProgress progress_[kNumStrings]{};
  uint32_t last_seq_ = 0;
  uint32_t last_pitch_print_ms_ = 0;
  uint32_t fft_cycles_ = 0;
  float32_t fft_output_[kFftLength];
  float32_t fft_input_[kFftLength];
  arm_rfft_fast_instance_f32 fft;
};
