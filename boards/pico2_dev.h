/**
 * SPDX-License-Identifier: 0BSD
 * @file pico2_dev.h
 * @brief Raspberry Pi Pico 2 + ST7789 breadboard defaults for local development.
 *
 * Uses a 240 x 320 ST7789 module so engineers can test UART logging without
 * Flipper One hardware. Build with -DBOARD_TARGET=pico2_dev.
 */

#ifndef BOARDS_PICO2_DEV_H
#define BOARDS_PICO2_DEV_H

#define BOARD_UART                   uart1
#define BOARD_UART_BAUD              115200u
#define BOARD_UART_TX_PIN            4u
#define BOARD_UART_RX_PIN            5u
#define BOARD_UART_DATA_BITS         8u
#define BOARD_UART_STOP_BITS         1u
#define BOARD_UART_PARITY            UART_PARITY_NONE
#define BOARD_UART_RX_IFLSEL         0u

#define BOARD_SPI                    spi0
#define BOARD_SPI_BAUD               62500000u
#define BOARD_SPI_SCK_PIN            18u
#define BOARD_SPI_MOSI_PIN           19u
#define BOARD_SPI_MISO_PIN           16u
#define BOARD_LCD_CS_PIN             17u
#define BOARD_LCD_DC_PIN             20u
#define BOARD_LCD_RST_PIN            21u
#define BOARD_LCD_BL_PIN             22u
#define BOARD_LCD_BL_ACTIVE_HIGH     1

#define BOARD_DISPLAY_WIDTH          240u
#define BOARD_DISPLAY_HEIGHT         320u
#define BOARD_DISPLAY_X_OFFSET       0u
#define BOARD_DISPLAY_Y_OFFSET       0u
#define BOARD_ST7789_MADCTL          0x00u
#define BOARD_ST7789_INVERT          1

/** Dev kit has no CPU interconnect; GPIOs are inert placeholders. */
#define BOARD_CPU_PWR_EN_PIN         25u
#define BOARD_CPU_BOOT_PIN           26u
#define BOARD_FB_READY_PIN           27u
#define BOARD_CPU_PG_PIN             28u
#define BOARD_CPU_PWR_EN_ACTIVE_HIGH 1
#define BOARD_CPU_BOOT_ACTIVE_HIGH   1
#define BOARD_FB_READY_ACTIVE_HIGH   1
#define BOARD_CPU_PG_ACTIVE_HIGH     1
#define BOARD_CPU_PG_TIMEOUT_MS      100u

#endif /* BOARDS_PICO2_DEV_H */
