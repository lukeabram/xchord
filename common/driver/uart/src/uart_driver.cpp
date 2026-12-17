#include <uart_driver.h>

void UARTDriver::init(UART_HandleTypeDef *huart) {
  huart_ = huart;
  arm_rx();
  // Send anything printed before the UART was ready.
  start_tx();
}

void UARTDriver::arm_rx() {
  rx_armed_ = HAL_UART_Receive_IT(huart_, &rx_byte_, 1) == HAL_OK;
}

// Sends the next contiguous run of queued bytes. Called from the main loop
// only while no transfer is in flight, and from the TX complete interrupt, so
// the two never run it at the same time.
void UARTDriver::start_tx() {
  if (huart_ == nullptr || tx_in_flight_ != 0)
    return;
  const uint8_t *data = nullptr;
  const size_t length = tx_.peek(data);
  if (length == 0)
    return;
  tx_in_flight_ = static_cast<uint16_t>(length);
  if (HAL_UART_Transmit_IT(huart_, data, static_cast<uint16_t>(length)) !=
      HAL_OK)
    tx_in_flight_ = 0; // process() retries
}

void UARTDriver::process() {
  if (huart_ == nullptr)
    return;
  if (!rx_armed_ && huart_->RxState == HAL_UART_STATE_READY)
    arm_rx();
  start_tx();
}

size_t UARTDriver::read(uint8_t *destination, size_t capacity) {
  size_t count = 0;
  while (count < capacity && rx_.pop(destination[count]))
    ++count;
  return count;
}

size_t UARTDriver::write(const char *data, size_t length) {
  const size_t queued =
      tx_.push(reinterpret_cast<const uint8_t *>(data), length);
  if (queued < length)
    tx_dropped_.fetch_add(length - queued, std::memory_order_relaxed);
  start_tx();
  return queued;
}

UARTDriver::Stats UARTDriver::stats() const {
  return {rx_dropped_.load(std::memory_order_relaxed),
          rx_errors_.load(std::memory_order_relaxed),
          tx_dropped_.load(std::memory_order_relaxed)};
}

void UARTDriver::on_rx_complete() {
  if (!rx_.push(rx_byte_))
    rx_dropped_.fetch_add(1, std::memory_order_relaxed);
  arm_rx();
}

void UARTDriver::on_tx_complete() {
  tx_.consume(tx_in_flight_);
  tx_in_flight_ = 0;
  start_tx();
}

void UARTDriver::on_error() {
  rx_errors_.fetch_add(1, std::memory_order_relaxed);
  // The HAL aborts an interrupt-mode reception on an overrun; parity, framing
  // and noise errors leave it running. Re-arm only if it was aborted.
  if (huart_->RxState == HAL_UART_STATE_READY)
    arm_rx();
}
