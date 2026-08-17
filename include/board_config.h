/**
 * @file board_config.h
 * @brief Pin map, clocks, and geometry for the RP2350 boot logger.
 *
 * Defaults match a Raspberry Pi Pico 2 (RP2350) with an ST7789 panel on SPI0
 * and UART1 receiving the RK3576 console. Override these macros for the
 * Flipper One pinmux without touching driver code.
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "hardware/spi.h"
#include "hardware/uart.h"

/* -------------------------------------------------------------------------- */
/* System clock                                                               */
/* -------------------------------------------------------------------------- */

/** Target system clock in kHz (RP2350 default). */
#define BOARD_SYS_CLOCK_KHZ          150000u

/* -------------------------------------------------------------------------- */
/* UART log interconnect (RK3576 TX -> RP2350 RX)                             */
/* -------------------------------------------------------------------------- */

#define BOARD_UART                   uart1
#define BOARD_UART_BAUD              115200u
#define BOARD_UART_TX_PIN            4u  /**< Unused by the logger; parked. */
#define BOARD_UART_RX_PIN            5u  /**< RK3576 boot console TX. */
#define BOARD_UART_DATA_BITS         8u
#define BOARD_UART_STOP_BITS         1u
#define BOARD_UART_PARITY            UART_PARITY_NONE

/**
 * UART RX FIFO interrupt watermark (IFLS RXIFLSEL field).
 * 0 = trigger at 1/8 full so the receive task wakes before the 32-byte FIFO
 * fills at 115200 baud.
 */
#define BOARD_UART_RX_IFLSEL         0u

/* -------------------------------------------------------------------------- */
/* SPI display interconnect (ST7789)                                          */
/* -------------------------------------------------------------------------- */

#define BOARD_SPI                    spi0
#define BOARD_SPI_BAUD               62500000u
#define BOARD_SPI_SCK_PIN            18u
#define BOARD_SPI_MOSI_PIN           19u
#define BOARD_SPI_MISO_PIN           16u /**< Unused; ST7789 is write-only. */
#define BOARD_LCD_CS_PIN             17u
#define BOARD_LCD_DC_PIN             20u
#define BOARD_LCD_RST_PIN            21u
#define BOARD_LCD_BL_PIN             22u
#define BOARD_LCD_BL_ACTIVE_HIGH     1

/** Panel resolution in pixels. */
#define BOARD_DISPLAY_WIDTH          240u
#define BOARD_DISPLAY_HEIGHT         320u

/** Optional CASET/RASET origin for panels with a hidden row/column offset. */
#define BOARD_DISPLAY_X_OFFSET       0u
#define BOARD_DISPLAY_Y_OFFSET       0u

/**
 * ST7789 MADCTL value. 0x00 = portrait, RGB. Some modules need 0x08 (BGR)
 * and/or MX/MY/MV bits; keep this in one place.
 */
#define BOARD_ST7789_MADCTL          0x00u

/** Non-zero to send INVON during init (typical for ST7789 modules). */
#define BOARD_ST7789_INVERT          1

/* -------------------------------------------------------------------------- */
/* Terminal geometry (8x16 monospaced)                                        */
/* -------------------------------------------------------------------------- */

#define BOARD_FONT_WIDTH             8u
#define BOARD_FONT_HEIGHT            16u
#define BOARD_TERM_COLS              (BOARD_DISPLAY_WIDTH / BOARD_FONT_WIDTH)
#define BOARD_TERM_ROWS              (BOARD_DISPLAY_HEIGHT / BOARD_FONT_HEIGHT)

#define BOARD_TERM_FG_RGB565         0x07E0u /**< Green. */
#define BOARD_TERM_BG_RGB565         0x0000u /**< Black. */

/** Display task refresh rate in frames per second. */
#define BOARD_DISPLAY_FPS            30u

/* -------------------------------------------------------------------------- */
/* UART ring buffer                                                           */
/* -------------------------------------------------------------------------- */

/** Must be a power of two. 32 KiB holds ~2.8 s of continuous 115200 UART. */
#define BOARD_LOG_BUFFER_SIZE        32768u

#endif /* BOARD_CONFIG_H */
