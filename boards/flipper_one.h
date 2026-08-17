/**
 * SPDX-License-Identifier: 0BSD
 * @file flipper_one.h
 * @brief Flipper One RP2350 pinmux and panel geometry (2026 prototype).
 *
 * Pin assignments are placeholders aligned with the CPU/MCU interconnect roles
 * documented in the Flipper One master spec. Validate against the hardware
 * design package before production bring-up.
 */

#ifndef BOARDS_FLIPPER_ONE_H
#define BOARDS_FLIPPER_ONE_H

/* -------------------------------------------------------------------------- */
/* UART: RK3576 pre-boot console log stream -> RP2350                         */
/* -------------------------------------------------------------------------- */

#define BOARD_UART                   uart1
#define BOARD_UART_BAUD              115200u
#define BOARD_UART_TX_PIN            13u /**< Parked; logger is RX-only. */
#define BOARD_UART_RX_PIN            12u /**< RK3576 boot console TX. */
#define BOARD_UART_DATA_BITS         8u
#define BOARD_UART_STOP_BITS         1u
#define BOARD_UART_PARITY            UART_PARITY_NONE
#define BOARD_UART_RX_IFLSEL         0u

/* -------------------------------------------------------------------------- */
/* SPI: shared CPU<->MCU framebuffer link; MCU drives panel during boot     */
/* -------------------------------------------------------------------------- */

#define BOARD_SPI                    spi0
#define BOARD_SPI_BAUD               62500000u
#define BOARD_SPI_SCK_PIN            14u
#define BOARD_SPI_MOSI_PIN           15u /**< Panel data during boot; CPU MOSI at runtime. */
#define BOARD_SPI_MISO_PIN           16u /**< CPU MOSI direction at runtime (framebuffer in). */
#define BOARD_LCD_CS_PIN             17u
#define BOARD_LCD_DC_PIN             18u
#define BOARD_LCD_RST_PIN            19u
#define BOARD_LCD_BL_PIN             20u
#define BOARD_LCD_BL_ACTIVE_HIGH     1

/** Flipper One built-in panel: 256 x 144 pixels. */
#define BOARD_DISPLAY_WIDTH          256u
#define BOARD_DISPLAY_HEIGHT         144u
#define BOARD_DISPLAY_X_OFFSET       0u
#define BOARD_DISPLAY_Y_OFFSET       0u

/** Landscape RGB565; adjust when the production panel datasheet is available. */
#define BOARD_ST7789_MADCTL          0x60u
#define BOARD_ST7789_INVERT          1

/* -------------------------------------------------------------------------- */
/* Boot / power sequencing (UART & GPIO interconnect)                         */
/* -------------------------------------------------------------------------- */

#define BOARD_CPU_PWR_EN_PIN         21u /**< Hold RK3576 power rails enabled. */
#define BOARD_CPU_BOOT_PIN           22u /**< Boot mode strap to RK3576. */
#define BOARD_FB_READY_PIN           23u /**< Input: Linux framebuffer driver ready. */
#define BOARD_CPU_PG_PIN             24u /**< Input: RK3576 power-good. */
#define BOARD_CPU_PWR_EN_ACTIVE_HIGH 1
#define BOARD_CPU_BOOT_ACTIVE_HIGH   1
#define BOARD_FB_READY_ACTIVE_HIGH   1
#define BOARD_CPU_PG_ACTIVE_HIGH     1

/** Milliseconds to wait for CPU power-good before continuing boot log display. */
#define BOARD_CPU_PG_TIMEOUT_MS      5000u

#endif /* BOARDS_FLIPPER_ONE_H */
