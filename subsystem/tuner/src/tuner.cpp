// Tuner subsystem is reponsible for executing the functions that result in a
// string getting tuned

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <musician.h>
#include <stm32h7xx_hal.h>
#include <tuner.h>

namespace {
constexpr float32_t kPi = 3.14159265358979323846f;
constexpr float kBinHz = kPiezoSampleRate / kFftLength; // 23.4375
// Lowest pitch the tuner will register. Bins below this are ignored by the
// peak search.
constexpr float kMinPitchHz = 100.0f;
// First bin whose centre is at or above kMinPitchHz (ceil without <cmath>,
// which isn't constexpr).
constexpr size_t kMinPitchBin =
    static_cast<size_t>(kMinPitchHz / kBinHz) +
    (static_cast<size_t>(kMinPitchHz / kBinHz) * kBinHz < kMinPitchHz ? 1 : 0);
static_assert(kMinPitchBin >= 1 && kMinPitchBin < kFftLength / 2 - 1,
              "kMinPitchHz must fall inside the FFT's usable range");
// Highest pitch the tuner will register. Bins above this are ignored by the
// peak search.
constexpr float kMaxPitchHz = 500.0f;
// Last bin whose centre is at or below kMaxPitchHz (floor).
constexpr size_t kMaxPitchBin = static_cast<size_t>(kMaxPitchHz / kBinHz);
static_assert(kMaxPitchBin >= kMinPitchBin && kMaxPitchBin < kFftLength / 2,
              "kMaxPitchHz must be above kMinPitchHz and inside the FFT");
// A tune finishes once a fresh reading is within this of the target.
constexpr float kTuneToleranceHz = 1.0f;
// How long the actuator is driven to pluck the string.
constexpr uint32_t kPluckMs = 50;
// Blocks to wait for a usable reading after a pluck before plucking again.
constexpr size_t kListenBlocks = 12;
// Extra plucks allowed per tuning step when no pitch is heard.
constexpr size_t kMaxRepluck = 2;
// Peak magnitude (fraction of full scale) a block must exceed for its pitch
// to drive a tuning step.
constexpr float32_t kMinTuneMagnitude = 0.01f;
// A reading is only acted on if it is within this of the last pitch acted on
// in the same tune. Larger jumps are treated as harmonics or noise.
constexpr float kMaxJumpHz = 15.0f;
// How often the raw pitch of the latest FFT is printed, unconditionally.
constexpr uint32_t kPitchPrintPeriodMs = 1000;
} // namespace

void Tuner::init() {
  arm_rfft_fast_init_f32(&fft, kFftLength);
  printf("Tuner Subsystem Initialized\r\n");
}

void Tuner::set_current(uint8_t id, float hz) {
  strings_[id].current_hz = hz;
  printf("String %u current frequency: %f Hz\r\n", id, static_cast<double>(hz));
}

void Tuner::tune(uint8_t id, float target_hz) {
  strings_[id].target_hz = target_hz;
  TuneProgress &progress = progress_[id];
  // Forget the old reference so the first pitch heard this tune seeds it.
  progress.have_reference = false;
  progress.phase = TunePhase::PLUCK;
  progress.plucks_left = kMaxRepluck;
  progress.fresh_reading = false;
}

bool Tuner::pluck() { return plucker_->pulse(kPluckMs); }

void Tuner::finish_tune(uint8_t id, const char *reason) {
  progress_[id].phase = TunePhase::IDLE;
  printf("String %u: tune finished (%s), at %f Hz, target %f Hz\r\n", id,
         reason, static_cast<double>(progress_[id].acted_hz),
         static_cast<double>(strings_[id].target_hz));
}

// Strongest bin between kMinPitchHz and kMaxPitchHz. Bins below the range (DC,
// rumble, motor noise) and above it (harmonics, hiss) are never registered as
// a pitch.
size_t Tuner::find_max_bucket() {
  float32_t max_mag_squared = 0.0f;
  size_t k = kMinPitchBin;
  for (size_t i = kMinPitchBin; i <= kMaxPitchBin; ++i) {
    float32_t real = fft_output_[2 * i];
    float32_t imag = fft_output_[2 * i + 1];
    float32_t magnitude_squared = real * real + imag * imag;
    if (magnitude_squared > max_mag_squared) {
      max_mag_squared = magnitude_squared;
      k = i;
    }
  }
  return k;
}

// Amplitude of the strongest bin in the last FFT, as a fraction of full scale
// (1.0 = full-scale sine). 4/N undoes the FFT length and the Hann window's
// coherent gain of 0.5.
float32_t Tuner::peak_magnitude() {
  const size_t bin = find_max_bucket();
  const float32_t real = fft_output_[2 * bin];
  const float32_t imag = fft_output_[2 * bin + 1];
  return sqrtf(real * real + imag * imag) * 4.0f / kFftLength;
}

// Find the strongest bin, then refine it to a fractional bin with a
// power-weighted centroid of the peak and its two neighbours.
std::pair<size_t, float32_t> Tuner::interpolate() {
  const size_t max_bucket = find_max_bucket();
  if (max_bucket == 0 || max_bucket >= kFftLength / 2 - 1) {
    return {max_bucket, static_cast<float32_t>(max_bucket) * kBinHz};
  }

  float32_t weighted_bin_sum = 0.0f;
  float32_t power_sum = 0.0f;
  for (size_t bin = max_bucket - 1; bin <= max_bucket + 1; ++bin) {
    const float32_t real = fft_output_[2 * bin];
    const float32_t imag = fft_output_[2 * bin + 1];
    const float32_t power = real * real + imag * imag;
    weighted_bin_sum += static_cast<float32_t>(bin) * power;
    power_sum += power;
  }

  const float32_t estimated_bin = power_sum > 0.0f
                                      ? weighted_bin_sum / power_sum
                                      : static_cast<float32_t>(max_bucket);
  return {max_bucket, estimated_bin * kBinHz};
}

void Tuner::run_fft(const MicBlock &block) {
  // Remove the DC bias (the piezo does not sit exactly at mid-scale) so its
  // window leakage into bin 1 cannot win the whole-spectrum peak search.
  float32_t mean = 0.0f;
  for (size_t i = 0; i < kFftLength; ++i)
    mean += static_cast<float32_t>(block.samples[i]);
  mean /= kFftLength;
  for (size_t i = 0; i < kFftLength; ++i) {
    const float32_t sample = (static_cast<float32_t>(block.samples[i]) - mean) /
                             32768.0f; // signed 16-bit
    // Reduce spectral leakage so the peak and its neighboring bins describe
    // the tone's main lobe instead of the hard edges of the capture block.
    const float32_t window =
        0.5f - 0.5f * cosf((2.0f * kPi * i) / (kFftLength - 1));
    fft_input_[i] = sample * window;
  }
  const uint32_t fft_start_cycles = DWT->CYCCNT;
  arm_rfft_fast_f32(&fft, fft_input_, fft_output_, 0);
  fft_cycles_ = DWT->CYCCNT - fft_start_cycles;
}

// Set this string's current_hz to the strongest pitch in the current FFT,
// every block. The reading is only actionable (fresh_reading) when it is loud
// enough to trust and within kMaxJumpHz of the last pitch acted on this tune;
// the first loud reading of a tune is always actionable.
void Tuner::update_string(uint8_t id) {
  StringState &string = strings_[id];
  TuneProgress &progress = progress_[id];
  string.current_hz = interpolate().second;
  // Too quiet to trust the pitch: no tuning decision is made from this block,
  // and no iteration is spent on it.
  const bool loud_enough = peak_magnitude() > kMinTuneMagnitude;
  const bool plausible =
      !progress.have_reference ||
      std::fabs(string.current_hz - progress.acted_hz) < kMaxJumpHz;

  progress.fresh_reading = loud_enough && plausible;
  if (!progress.fresh_reading && progress.listen_blocks_left > 0)
    --progress.listen_blocks_left;
}

void Tuner::step_toward_target(uint8_t id) {
  const StringState &string = strings_[id];
  const float acted_hz = progress_[id].acted_hz;
  const int32_t steps =
      std::clamp(stepsToTargetFreq(acted_hz, string.target_hz), -50, 50);
  printf("String %u: taking %ld steps to reach %f Hz from %f Hz\r\n", id, steps,
         static_cast<double>(string.target_hz), static_cast<double>(acted_hz));
  if (!motor_->request_steps(steps)) {
    printf("String %u: motor queue full, skipping this step\r\n", id);
    return;
  }
  progress_[id].plucks_left = kMaxRepluck;
  progress_[id].phase = TunePhase::PLUCK;
}

// Runs one string's pluck -> listen -> move cycle. The motor and actuator are
// shared, so each phase waits for both to be free before using them.
void Tuner::advance_tune(uint8_t id) {
  TuneProgress &progress = progress_[id];
  switch (progress.phase) {
  case TunePhase::IDLE:
    break;
  case TunePhase::PLUCK:
    // Pluck only once the last move has finished, so the reading is of the
    // string's new pitch.
    if (motor_->busy() || plucker_->busy() || !pluck())
      break;
    progress.phase = TunePhase::LISTEN;
    progress.listen_blocks_left = kListenBlocks;
    progress.fresh_reading = false;
    break;
  case TunePhase::LISTEN:
    if (progress.fresh_reading) {
      // Act on this reading: it becomes the reference the next one must be
      // close to. Keep stepping until a reading lands within tolerance of the
      // target.
      const StringState &string = strings_[id];
      progress.acted_hz = string.current_hz;
      progress.have_reference = true;
      if (std::fabs(progress.acted_hz - string.target_hz) <= kTuneToleranceHz)
        finish_tune(id, "in tune");
      else if (!motor_->busy())
        step_toward_target(id);
    } else if (progress.listen_blocks_left == 0) {
      if (progress.plucks_left == 0) {
        finish_tune(id, "no pitch heard");
      } else {
        --progress.plucks_left;
        printf("String %u: no pitch heard, plucking again\r\n", id);
        progress.phase = TunePhase::PLUCK;
      }
    }
    break;
  }
}

void Tuner::process() {
  const MicBlock block = microphone_->latest_block();
  if (block.seq != last_seq_) {
    last_seq_ = block.seq;
    run_fft(block);
    for (const StringState &string : strings_)
      update_string(string.id);
  }
  for (const StringState &string : strings_)
    advance_tune(string.id);

  // Print the raw peak of the latest FFT every second, whatever the tune
  // phase or signal level.
  const uint32_t now = HAL_GetTick();
  if (now - last_pitch_print_ms_ >= kPitchPrintPeriodMs) {
    last_pitch_print_ms_ = now;
    //    printf("Pitch: %f Hz (mag %f)\r\n", static_cast<double>(peak_hz()),
    //           static_cast<double>(peak_magnitude()));
  }
}
