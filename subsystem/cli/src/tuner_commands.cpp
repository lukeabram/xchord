#include <cli_commands.h>

#include <cmath>

namespace {
// Single string for now; commands take a string id once there are more.
constexpr uint8_t kString = 0;
constexpr float kMaxHz = 20000.0f;

Tuner &tuner(void *context) { return *static_cast<Tuner *>(context); }

CliStatus cmd_freq(void *context, const CliArgs &, Console &out) {
  const Tuner &t = tuner(context);
  if (t.block_seq() == 0) {
    out.write("FFT result not ready\r\n");
    return CliStatus::FAILED;
  }
  const StringState &string = t.string_state(kString);
  out.print("String %u: current %.2f Hz, target %.2f Hz\r\n", string.id,
            static_cast<double>(string.current_hz),
            static_cast<double>(string.target_hz));
  out.print("FFT: %lu cycles, block %lu\r\n",
            static_cast<unsigned long>(t.fft_cycles()),
            static_cast<unsigned long>(t.block_seq()));
  return CliStatus::OK;
}

CliStatus cmd_set_freq(void *context, const CliArgs &args, Console &) {
  float hz = 0.0f;
  if (!cli_parse_float(args[1], 0.001f, kMaxHz, hz))
    return CliStatus::USAGE;
  tuner(context).set_current(kString, hz);
  return CliStatus::OK;
}

CliStatus cmd_tune(void *context, const CliArgs &args, Console &out) {
  float hz = 0.0f;
  if (!cli_parse_float(args[1], 0.001f, kMaxHz, hz))
    return CliStatus::USAGE;
  tuner(context).tune(kString, hz);
  out.print("Tuning string %u to %.2f Hz\r\n", kString,
            static_cast<double>(hz));
  return CliStatus::OK;
}

CliStatus cmd_pluck(void *context, const CliArgs &, Console &out) {
  if (!tuner(context).pluck()) {
    out.write("Actuator busy\r\n");
    return CliStatus::FAILED;
  }
  return CliStatus::OK;
}

// Actuator state vs. the real pin, to tell a firmware hang from a hardware
// fault. ODR is what the firmware drives; IDR is what the pin actually reads.
CliStatus cmd_actuator(void *context, const CliArgs &, Console &out) {
  const LinearActuator &a = tuner(context).plucker();
  out.print("Actuator: %s for %lu ms, ODR %u, IDR %u, tick %lu\r\n",
            a.state_name(), static_cast<unsigned long>(a.ms_in_state()),
            a.output_latched() ? 1u : 0u, a.pin_level() ? 1u : 0u,
            static_cast<unsigned long>(HAL_GetTick()));
  return CliStatus::OK;
}

// Raw piezo block stats, to tell "no signal" from "wrong pitch". Samples are
// ADC counts minus 32768; values are shown as volts assuming VREF = 3.3 V.
CliStatus cmd_mic(void *context, const CliArgs &, Console &out) {
  Tuner &t = tuner(context);
  const MicBlock block = t.latest_block();
  if (block.seq == 0) {
    out.write("No ADC block yet\r\n");
    return CliStatus::FAILED;
  }
  int32_t lo = INT32_MAX, hi = INT32_MIN;
  double sum = 0.0;
  for (int32_t s : block.samples) {
    lo = s < lo ? s : lo;
    hi = s > hi ? s : hi;
    sum += s;
  }
  const double mean = sum / block.samples.size();
  double ac = 0.0;
  for (int32_t s : block.samples)
    ac += (s - mean) * (s - mean);
  const double rms = std::sqrt(ac / block.samples.size());
  constexpr double kVoltsPerCount = 3.3 / 65536.0;
  out.print("Block %lu: min %ld max %ld (raw %ld..%ld)\r\n",
            static_cast<unsigned long>(block.seq), static_cast<long>(lo),
            static_cast<long>(hi), static_cast<long>(lo + 32768),
            static_cast<long>(hi + 32768));
  out.print("DC %.3f V, AC rms %.1f counts (%.2f mV), p-p %.2f mV\r\n",
            (mean + 32768.0) * kVoltsPerCount, rms, rms * kVoltsPerCount * 1e3,
            (hi - lo) * kVoltsPerCount * 1e3);
  out.print("Peak: %.2f Hz\r\n", static_cast<double>(t.peak_hz()));
  return CliStatus::OK;
}

constexpr CliCommand kCommands[] = {
    {"mic", "", "show raw piezo ADC level, noise and spectral peak", 0, 0,
     cmd_mic},
    {"freq", "", "show the string's pitch and FFT timing", 0,
     0, cmd_freq},
    {"setFreq", "<hz>", "tell the tuner the string's current pitch", 1, 1,
     cmd_set_freq},
    {"tune", "<hz>", "pluck and tune the string to a target pitch", 1, 1,
     cmd_tune},
    {"pluck", "", "pluck the string once with the linear actuator", 0, 0,
     cmd_pluck},
    {"actuator", "", "show actuator state and the Pluck pin level", 0, 0,
     cmd_actuator},
};
} // namespace

CliCommandGroup tuner_commands(Tuner &tuner) { return {kCommands, &tuner}; }
