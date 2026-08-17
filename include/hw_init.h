/**
 * SPDX-License-Identifier: 0BSD
 * @file hw_init.h
 * @brief RP2350 clock, UART, SPI, and LCD GPIO bring-up.
 */

#ifndef HW_INIT_H
#define HW_INIT_H

#include <stdbool.h>

#include "hardware/spi.h"
#include "hardware/uart.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Callback invoked from the UART RX IRQ (notify-only).
 *
 * The hardware FIFO is not drained here. The callback must be ISR-safe
 * (typically vTaskNotifyGiveFromISR). The IRQ is masked until
 * hw_uart_rx_irq_enable(true) is called after the task empties the FIFO.
 */
typedef void (*hw_uart_rx_irq_cb_t)(void);

/**
 * @brief Configure the system clock, UART, SPI, and LCD control pins.
 *
 * The UART RX interrupt is registered but left masked until a callback is
 * installed and hw_uart_rx_irq_enable() is called.
 */
void hw_init(void);

/** @return The UART instance used for RK3576 boot logs. */
uart_inst_t *hw_uart(void);

/** @return The SPI instance used for the ST7789 panel. */
spi_inst_t *hw_spi(void);

/**
 * @brief Install the UART RX IRQ callback.
 * @param cb Function to run in IRQ context; NULL to clear.
 */
void hw_uart_set_rx_irq_callback(hw_uart_rx_irq_cb_t cb);

/**
 * @brief Mask or unmask the UART RX and receive-timeout interrupts.
 * @param enable true to allow RX IRQs.
 */
void hw_uart_rx_irq_enable(bool enable);

/**
 * @brief Re-initialise SPI as master after framebuffer handover reclaim.
 *
 * Used internally by spi_handover when returning to boot-logger mode.
 */
void hw_spi_reinit_master(void);

#ifdef __cplusplus
}
#endif

#endif /* HW_INIT_H */
