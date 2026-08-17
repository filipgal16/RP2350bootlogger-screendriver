/**
 * SPDX-License-Identifier: 0BSD
 * @file font.h
 * @brief 8x16 monospaced glyph lookup for the boot-log terminal.
 */

#ifndef FONT_H
#define FONT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FONT_WIDTH        8u
#define FONT_HEIGHT       16u
#define FONT_FIRST        32u  /**< Space. */
#define FONT_LAST         126u /**< Tilde. */
#define FONT_GLYPH_COUNT  (FONT_LAST - FONT_FIRST + 1u)

/**
 * @brief Return a 16-byte glyph bitmap for @p c.
 *
 * Each byte is one pixel row. Bit 0 is the left-most pixel. Characters
 * outside the printable ASCII range map to `'?'`.
 *
 * @param c Character to look up.
 * @return Pointer to 16 bytes of glyph data (never NULL).
 */
const uint8_t *font_glyph(char c);

#ifdef __cplusplus
}
#endif

#endif /* FONT_H */
