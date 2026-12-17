#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <driver.h>
#include <spsc_ring.h>
#include <stm32h7xx_hal.h>

void uart_irq_init();

// Interrupt-driven UART byte transport. The RX interrupt queues each received
// byte in an RX ring; write() queues bytes in a TX ring that the TX complete
// interrupt drains. Nothing waits on the UART: when a ring is full, bytes are
// dropped and counted in stats().
//
// read(), write() and process() are for the main loop only (write() must not
// be called from an interrupt, so no printf in ISRs). The on_*() hooks are
// for this UART's HAL callbacks, in interrupt context.
class UARTDriver : public I_Driver {
public:
  struct Stats {
    uint32_t rx_dropped; // RX ring full
    uint32_t rx_errors;  // overrun, framing, noise or parity errors
    uint32_t tx_dropped; // TX ring full
  };

  UARTDriver() = default;
  void init(UART_HandleTypeDef *huart);
  // Restarts reception or transmission if a HAL call was refused in an
  // interrupt.
  void process() override;
  // Moves up to capacity received bytes into destination and returns how many.
  size_t read(uint8_t *destination, size_t capacity);
  // Queues as much of data as fits and returns how many bytes were queued.
  size_t write(const char *data, size_t length);
  Stats stats() const;

  void on_rx_complete();
  void on_tx_complete();
  void on_error();

private:
  void arm_rx();
  void start_tx();

  UART_HandleTypeDef *huart_ = nullptr;
  uint8_t rx_byte_ = 0;
  SpscRing<256> rx_;
  // Sized for the longest burst of output (help, tmc dump) at 115200 baud.
  SpscRing<2048> tx_;
  std::atomic<bool> rx_armed_{false};
  // Bytes handed to HAL_UART_Transmit_IT and not yet sent; 0 when idle.
  std::atomic<uint16_t> tx_in_flight_{0};
  std::atomic<uint32_t> rx_dropped_{0};
  std::atomic<uint32_t> rx_errors_{0};
  std::atomic<uint32_t> tx_dropped_{0};
};
