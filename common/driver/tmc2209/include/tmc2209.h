#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <stm32h7xx_hal.h>

// Register access to TMC2209 stepper drivers over a single-wire, half-duplex
// UART (PDN_UART). Up to four drivers share one bus, selected by node address
// 0-3 (MS1/MS2 pins).
//
// Transfers are interrupt-driven and never block: start_read()/start_write()
// begin one, the UART's interrupts move the bytes and turn the line around
// for the reply, and poll() from the main loop reports when it is done. One
// transfer runs at a time.
class TMC2209 {
public:
  enum class Result : uint8_t {
    OK,
    TRANSMIT_FAILED,
    NO_REPLY,
    BAD_REPLY,
    NOT_ACKNOWLEDGED
  };

  TMC2209() = default;
  // Takes over the UART and sets its interrupt priority (see the .cpp).
  void init(UART_HandleTypeDef *huart);

  // Each returns false if a transfer is already running or init() was not
  // called.
  bool start_read(uint8_t node, uint8_t reg);
  // Writes, then confirms the driver counted it via the IFCNT register.
  bool start_write(uint8_t node, uint8_t reg, uint32_t value);
  bool busy() const { return op_ != Op::NONE; }

  // Advances the running transfer; call every main loop pass. Returns true
  // once, when the transfer finishes, with its result and, for a read, the
  // register value.
  bool poll(Result &result, uint32_t &value);

  // HAL callbacks for this driver's UART, in interrupt context.
  void on_tx_complete();
  void on_rx_complete();
  void on_error();

  static const char *to_string(Result result);
  static uint8_t crc8(const uint8_t *data, size_t length);

private:
  enum class Op : uint8_t { NONE, READ, WRITE };
  // A confirmed write is three transfers: read IFCNT, send, read IFCNT.
  enum class Step : uint8_t { READ, IFCNT_BEFORE, DATAGRAM, IFCNT_AFTER };
  enum class Bus : uint8_t { SENDING, RECEIVING, DONE, FAILED };

  bool send_read_request(uint8_t reg);
  bool send_write_datagram();
  bool send(size_t length, bool expect_reply);
  bool parse_reply(uint8_t reg, uint32_t &value) const;
  void advance();
  void finish(Result result, uint32_t value = 0);

  UART_HandleTypeDef *huart_ = nullptr;
  Op op_ = Op::NONE;
  Step step_ = Step::READ;
  uint8_t node_ = 0;
  uint8_t reg_ = 0;
  uint32_t value_ = 0;
  uint32_t ifcnt_before_ = 0;
  uint32_t started_ms_ = 0;
  uint8_t request_[8]{};
  uint8_t reply_[8]{};
  bool expect_reply_ = false;
  std::atomic<Bus> bus_{Bus::DONE};

  bool finished_ = false;
  Result result_ = Result::OK;
  uint32_t result_value_ = 0;
};
