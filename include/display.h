/**
 * SPDX-License-Identifier: 0BSD
 * @file display.h
 * @brief ST7789 SPI driver and monospaced terminal emulator.
 *
 * The driver keeps a character-cell grid in RAM and flushes only dirty
 * glyph rows over SPI. It is a raw text terminal: wrap, CR/LF, and
 * software scroll. No product UI lives here.
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Reset the ST7789, run the init sequence, and clear the terminal.
 *
 * Requires hw_init() so SPI and the CS/DC/RST/BL pins are already configured.
 */
void display_init(void);

/**
 * @brief Fill the panel and the character grid with @p color / spaces.
 * @param color RGB565 background used for the hardware fill.
 */
void display_clear(uint16_t color);

/**
 * @brief Insert one character into the terminal (wrap + scroll).
 * @param c Byte from the UART log stream.
 */
void display_putc(char c);

/**
 * @brief Insert @p n characters from @p s.
 * @param s Byte buffer (not necessarily NUL-terminated).
 * @param n Number of bytes to consume.
 */
void display_write(const char *s, size_t n);

/**
 * @brief Push dirty glyph rows to the ST7789 over SPI.
 *
 * No-op when nothing has changed since the last flush.
 */
void display_flush(void);

/**
 * @brief Blit a full RGB565 framebuffer received from the RK3576 CPU.
 *
 * @param rgb565 Must point to BOARD_FB_SIZE_BYTES (256x144x2 on Flipper One).
 */
void display_blit_framebuffer(const uint8_t *rgb565);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_H */
