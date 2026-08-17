/**
 * SPDX-License-Identifier: 0BSD
 * @file hw_init.c
 * @brief Clock, UART, SPI, and LCD GPIO initialisation for the RP2350.
 */

#include "hw_init.h"

#include "board_config.h"

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/regs/uart.h"
#include "hardware/spi.h"
#include "hardware/uart.h"

#include <stddef.h>

static hw_uart_rx_irq_cb_t s_uart_rx_cb;

static uint uart_irq_number(void)
{
    return (uart_get_index(BOARD_UART) == 0u) ? UART0_IRQ : UART1_IRQ;
}

/**
 * @brief Notify-only UART RX ISR.
 *
 * Masks further RX interrupts and hands off to the registered callback.
 * The UART receive task is responsible for draining the hardware FIFO.
 */
static void uart_rx_irq_handler(void)
{
    uart_set_irq_enables(BOARD_UART, false, false);
    if (s_uart_rx_cb != NULL) {
        s_uart_rx_cb();
    }
}

static void init_uart(void)
{
    uart_init(BOARD_UART, BOARD_UART_BAUD);
    gpio_set_function(BOARD_UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(BOARD_UART_RX_PIN, GPIO_FUNC_UART);
    uart_set_hw_flow(BOARD_UART, false, false);
    uart_set_format(BOARD_UART, BOARD_UART_DATA_BITS, BOARD_UART_STOP_BITS, BOARD_UART_PARITY);
    uart_set_fifo_enabled(BOARD_UART, true);

    hw_write_masked(&uart_get_hw(BOARD_UART)->ifls,
                    BOARD_UART_RX_IFLSEL << UART_UARTIFLS_RXIFLSEL_LSB,
                    UART_UARTIFLS_RXIFLSEL_BITS);

    irq_set_exclusive_handler(uart_irq_number(), uart_rx_irq_handler);
    irq_set_enabled(uart_irq_number(), true);
    uart_set_irq_enables(BOARD_UART, false, false);
}

static void init_lcd_gpio(void)
{
    const uint pins[] = {
        BOARD_LCD_CS_PIN,
        BOARD_LCD_DC_PIN,
        BOARD_LCD_RST_PIN,
        BOARD_LCD_BL_PIN,
    };

    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        gpio_init(pins[i]);
        gpio_set_dir(pins[i], GPIO_OUT);
    }

    gpio_put(BOARD_LCD_CS_PIN, 1);
    gpio_put(BOARD_LCD_DC_PIN, 1);
    gpio_put(BOARD_LCD_RST_PIN, 1);
    gpio_put(BOARD_LCD_BL_PIN, BOARD_LCD_BL_ACTIVE_HIGH ? 0 : 1);
}

static void init_spi(void)
{
    spi_init(BOARD_SPI, BOARD_SPI_BAUD);
    spi_set_format(BOARD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(BOARD_SPI_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(BOARD_SPI_MOSI_PIN, GPIO_FUNC_SPI);
}

void hw_spi_reinit_master(void)
{
    spi_deinit(BOARD_SPI);
    init_spi();
}

void hw_init(void)
{
    set_sys_clock_khz(BOARD_SYS_CLOCK_KHZ, true);
    init_lcd_gpio();
    init_spi();
    init_uart();
}

uart_inst_t *hw_uart(void)
{
    return BOARD_UART;
}

spi_inst_t *hw_spi(void)
{
    return BOARD_SPI;
}

void hw_uart_set_rx_irq_callback(hw_uart_rx_irq_cb_t cb)
{
    s_uart_rx_cb = cb;
}

void hw_uart_rx_irq_enable(bool enable)
{
    uart_set_irq_enables(BOARD_UART, enable, false);
}
