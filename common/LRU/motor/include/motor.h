#pragma once

#include <cstdint>
#include <etl/queue.h>
#include <lru.h>
#include <stepper.h>

// The tuning motor. Moves are requested by the CLI and the Tuner and carried
// out in order by process(), from the main loop.
class Motor : public I_LRU {
public:
  Motor() = default;
  void init() override;
  void process() override;

  // Each returns false if the request queue is full.
  bool request_steps(int32_t count);   // negative = left
  bool request_goto(int32_t position); // absolute, in steps
  bool request_zero();                 // call the current position 0

  // True while a request is queued or in progress.
  bool busy() const { return !requests_.empty(); }

private:
  struct MoveRequest {
    enum class Kind : uint8_t { BY, TO, ZERO };
    Kind kind;
    int32_t value;
  };

  bool request(MoveRequest::Kind kind, int32_t value);
  void move_by(int64_t distance);

  Stepper stepper_driver_;
  int32_t position_ = 0;
  etl::queue<MoveRequest, 4> requests_;
};
