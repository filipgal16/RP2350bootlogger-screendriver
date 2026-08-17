/**
 * SPDX-License-Identifier: 0BSD
 * @file board_config.h
 * @brief Common clocks, terminal geometry, and board pin selection.
 *
 * Board-specific pins live in boards/flipper_one.h (default) or
 * boards/pico2_dev.h. Select at configure time:
 *   cmake -S . -B build -DBOARD_TARGET=flipper_one
 *   cmake -S . -B build -DBOARD_TARGET=pico2_dev
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "hardware/spi.h"
#include "hardware/uart.h"

#if defined(BOARD_TARGET_PICO2_DEV)
#include "pico2_dev.h"
#else
#include "flipper_one.h"
#endif

/* -------------------------------------------------------------------------- */
/* System clock                                                               */
/* -------------------------------------------------------------------------- */

#define BOARD_SYS_CLOCK_KHZ          150000u

/* -------------------------------------------------------------------------- */
/* Terminal geometry (8x16 monospaced)                                        */
/* -------------------------------------------------------------------------- */

#define BOARD_FONT_WIDTH             8u
#define BOARD_FONT_HEIGHT            16u
#define BOARD_TERM_COLS              (BOARD_DISPLAY_WIDTH / BOARD_FONT_WIDTH)
#define BOARD_TERM_ROWS              (BOARD_DISPLAY_HEIGHT / BOARD_FONT_HEIGHT)

#define BOARD_TERM_FG_RGB565         0x07E0u /**< Green. */
#define BOARD_TERM_BG_RGB565         0x0000u /**< Black. */

#define BOARD_DISPLAY_FPS            30u

/* -------------------------------------------------------------------------- */
/* Framebuffer (256 x 144 RGB565 = 73 728 bytes)                              */
/* -------------------------------------------------------------------------- */

#define BOARD_FB_PIXEL_BYTES         2u
#define BOARD_FB_SIZE_BYTES          (BOARD_DISPLAY_WIDTH * BOARD_DISPLAY_HEIGHT * BOARD_FB_PIXEL_BYTES)

/* -------------------------------------------------------------------------- */
/* UART ring buffer                                                           */
/* -------------------------------------------------------------------------- */

#define BOARD_LOG_BUFFER_SIZE        32768u

#endif /* BOARD_CONFIG_H */
