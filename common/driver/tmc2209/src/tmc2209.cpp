#include <tmc2209.h>

namespace {
constexpr uint8_t kSync = 0x05;
constexpr uint8_t kMasterAddress = 0xFF;
constexpr uint8_t kWriteBit = 0x80;
constexpr uint8_t kIfcntRegister = 0x02;
// A request plus its reply is 12 bytes (about 1 ms at 115200 baud) and the
// driver answers after SENDDELAY (8 bit times by default), so each transfer
// is well within this.
constexpr uint32_t kTimeoutMs = 10;
// CubeMX enables UART4's interrupt at priority 0, level with the I2S DMA and
// SysTick. Register traffic is not time-critical, so run it below the I2S
// DMA (0) and the console UART (5). Set the same value in the .ioc so
// regenerating code does not undo it.
constexpr uint32_t kIrqPriority = 6;
} // namespace

// CRC8 with polynomial x^8 + x^2 + x + 1, bits taken LSB first, as given in
// the TMC2209 datasheet.
uint8_t TMC2209::crc8(const uint8_t *data, size_t length) {
  uint8_t crc = 0;
  for (size_t i = 0; i < length; ++i) {
    uint8_t byte = data[i];
    for (int bit = 0; bit < 8; ++bit) {
      if ((crc >> 7) ^ (byte & 0x01))
        crc = static_cast<uint8_t>((crc << 1) ^ 0x07);
      else
        crc = static_cast<uint8_t>(crc << 1);
      byte >>= 1;
    }
  }
  return crc;
}

void TMC2209::init(UART_HandleTypeDef *huart) {
  huart_ = huart;
  if (huart_->Instance == UART4)
    HAL_NVIC_SetPriority(UART4_IRQn, kIrqPriority, 0);
}

bool TMC2209::start_read(uint8_t node, uint8_t reg) {
  if (huart_ == nullptr || busy())
    return false;
  op_ = Op::READ;
  step_ = Step::READ;
  node_ = node;
  reg_ = static_cast<uint8_t>(reg & 0x7F);
  if (!send_read_request(reg_))
    finish(Result::TRANSMIT_FAILED);
  return true;
}

bool TMC2209::start_write(uint8_t node, uint8_t reg, uint32_t value) {
  if (huart_ == nullptr || busy())
    return false;
  op_ = Op::WRITE;
  step_ = Step::IFCNT_BEFORE;
  node_ = node;
  reg_ = static_cast<uint8_t>(reg & 0x7F);
  value_ = value;
  if (!send_read_request(kIfcntRegister))
    finish(Result::TRANSMIT_FAILED);
  return true;
}

bool TMC2209::send_read_request(uint8_t reg) {
  request_[0] = kSync;
  request_[1] = node_;
  request_[2] = reg;
  request_[3] = crc8(request_, 3);
  return send(4, true);
}

bool TMC2209::send_write_datagram() {
  request_[0] = kSync;
  request_[1] = node_;
  request_[2] = static_cast<uint8_t>(reg_ | kWriteBit);
  request_[3] = static_cast<uint8_t>(value_ >> 24);
  request_[4] = static_cast<uint8_t>(value_ >> 16);
  request_[5] = static_cast<uint8_t>(value_ >> 8);
  request_[6] = static_cast<uint8_t>(value_);
  request_[7] = crc8(request_, 7);
  return send(8, false);
}

// Starts sending request_. If a reply is expected, on_tx_complete() switches
// the line to receive.
bool TMC2209::send(size_t length, bool expect_reply) {
  expect_reply_ = expect_reply;
  started_ms_ = HAL_GetTick();
  bus_ = Bus::SENDING;
  HAL_HalfDuplex_EnableTransmitter(huart_);
  if (HAL_UART_Transmit_IT(huart_, request_, static_cast<uint16_t>(length)) !=
      HAL_OK) {
    bus_ = Bus::DONE;
    return false;
  }
  return true;
}

// The transmit complete interrupt fires after the last stop bit. The driver
// waits at least 8 bit times (SENDDELAY) before replying, so switching to
// receive here, rather than in the main loop, is always in time for the first
// reply byte.
void TMC2209::on_tx_complete() {
  if (!expect_reply_) {
    bus_ = Bus::DONE;
    return;
  }
  HAL_HalfDuplex_EnableReceiver(huart_);
  // Drop anything left over from before this request.
  __HAL_UART_CLEAR_FLAG(huart_, UART_CLEAR_OREF | UART_CLEAR_NEF |
                                    UART_CLEAR_FEF | UART_CLEAR_PEF);
  __HAL_UART_SEND_REQ(huart_, UART_RXDATA_FLUSH_REQUEST);
  bus_ = Bus::RECEIVING;
  if (HAL_UART_Receive_IT(huart_, reply_, sizeof(reply_)) != HAL_OK)
    bus_ = Bus::FAILED;
}

void TMC2209::on_rx_complete() { bus_ = Bus::DONE; }

void TMC2209::on_error() { bus_ = Bus::FAILED; }

bool TMC2209::poll(Result &result, uint32_t &value) {
  if (op_ != Op::NONE) {
    const Bus bus = bus_;
    if (bus == Bus::DONE) {
      advance();
    } else if (bus == Bus::FAILED) {
      finish(expect_reply_ ? Result::NO_REPLY : Result::TRANSMIT_FAILED);
    } else if (HAL_GetTick() - started_ms_ > kTimeoutMs) {
      HAL_UART_Abort_IT(huart_);
      finish(bus == Bus::RECEIVING ? Result::NO_REPLY
                                   : Result::TRANSMIT_FAILED);
    }
  }
  if (!finished_)
    return false;
  finished_ = false;
  result = result_;
  value = result_value_;
  return true;
}

bool TMC2209::parse_reply(uint8_t reg, uint32_t &value) const {
  if (reply_[0] != kSync || reply_[1] != kMasterAddress || reply_[2] != reg ||
      reply_[7] != crc8(reply_, 7))
    return false;
  value = (static_cast<uint32_t>(reply_[3]) << 24) |
          (static_cast<uint32_t>(reply_[4]) << 16) |
          (static_cast<uint32_t>(reply_[5]) << 8) | reply_[6];
  return true;
}

// Moves to the next step once the bus has finished the current one.
void TMC2209::advance() {
  uint32_t value = 0;
  switch (step_) {
  case Step::READ:
    if (!parse_reply(reg_, value))
      return finish(Result::BAD_REPLY);
    return finish(Result::OK, value);
  case Step::IFCNT_BEFORE:
    if (!parse_reply(kIfcntRegister, ifcnt_before_))
      return finish(Result::BAD_REPLY);
    step_ = Step::DATAGRAM;
    if (!send_write_datagram())
      finish(Result::TRANSMIT_FAILED);
    return;
  case Step::DATAGRAM:
    step_ = Step::IFCNT_AFTER;
    if (!send_read_request(kIfcntRegister))
      finish(Result::TRANSMIT_FAILED);
    return;
  case Step::IFCNT_AFTER:
    if (!parse_reply(kIfcntRegister, value))
      return finish(Result::BAD_REPLY);
    // IFCNT is an 8-bit counter of successful writes.
    return finish(((value - ifcnt_before_) & 0xFF) == 1
                      ? Result::OK
                      : Result::NOT_ACKNOWLEDGED);
  }
}

void TMC2209::finish(Result result, uint32_t value) {
  op_ = Op::NONE;
  bus_ = Bus::DONE;
  finished_ = true;
  result_ = result;
  result_value_ = value;
}

const char *TMC2209::to_string(Result result) {
  switch (result) {
  case Result::OK:
    return "ok";
  case Result::TRANSMIT_FAILED:
    return "transmit failed";
  case Result::NO_REPLY:
    return "no reply";
  case Result::BAD_REPLY:
    return "bad reply (sync, address or CRC mismatch)";
  case Result::NOT_ACKNOWLEDGED:
    return "write not acknowledged (IFCNT did not advance)";
  }
  return "unknown";
}
