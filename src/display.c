/**
 * SPDX-License-Identifier: 0BSD
 * @file display.c
 * @brief Lightweight ST7789 SPI driver with a wrapping, scrolling terminal.
 */

#include "display.h"

#include "board_config.h"
#include "font.h"
#include "hw_init.h"

#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/time.h"

#include <string.h>

#if BOARD_TERM_ROWS > 32u
#error "s_dirty is a 32-bit bitmap; BOARD_TERM_ROWS must be <= 32"
#endif

/* ST7789 command set (subset). */
#define ST7789_SWRESET  0x01u
#define ST7789_SLPOUT   0x11u
#define ST7789_NORON    0x13u
#define ST7789_INVOFF   0x20u
#define ST7789_INVON    0x21u
#define ST7789_DISPON   0x29u
#define ST7789_CASET    0x2Au
#define ST7789_RASET    0x2Bu
#define ST7789_RAMWR    0x2Cu
#define ST7789_MADCTL   0x36u
#define ST7789_COLMOD   0x3Au

#define COLMOD_16BIT    0x55u

static char s_cells[BOARD_TERM_ROWS][BOARD_TERM_COLS];
static uint32_t s_dirty; /**< Bit i set => glyph row i needs a SPI refresh. */
static uint8_t s_cx;
static uint8_t s_cy;

/** One glyph-row of RGB565 pixels (width x font height). Static, not malloc. */
static uint16_t s_line[BOARD_DISPLAY_WIDTH * BOARD_FONT_HEIGHT];

static void lcd_write_cmd(uint8_t cmd)
{
    gpio_put(BOARD_LCD_DC_PIN, 0);
    gpio_put(BOARD_LCD_CS_PIN, 0);
    spi_write_blocking(hw_spi(), &cmd, 1);
    gpio_put(BOARD_LCD_CS_PIN, 1);
}

static void lcd_write_data(const uint8_t *data, size_t len)
{
    if (data == NULL || len == 0u) {
        return;
    }
    gpio_put(BOARD_LCD_DC_PIN, 1);
    gpio_put(BOARD_LCD_CS_PIN, 0);
    spi_write_blocking(hw_spi(), data, len);
    gpio_put(BOARD_LCD_CS_PIN, 1);
}

static void lcd_write_cmd_data(uint8_t cmd, const uint8_t *data, size_t len)
{
    lcd_write_cmd(cmd);
    lcd_write_data(data, len);
}

static void lcd_hw_reset(void)
{
    gpio_put(BOARD_LCD_RST_PIN, 0);
    sleep_ms(20);
    gpio_put(BOARD_LCD_RST_PIN, 1);
    sleep_ms(150);
}

static void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    const uint16_t xs = (uint16_t)(x0 + BOARD_DISPLAY_X_OFFSET);
    const uint16_t xe = (uint16_t)(x1 + BOARD_DISPLAY_X_OFFSET);
    const uint16_t ys = (uint16_t)(y0 + BOARD_DISPLAY_Y_OFFSET);
    const uint16_t ye = (uint16_t)(y1 + BOARD_DISPLAY_Y_OFFSET);

    const uint8_t caset[4] = {
        (uint8_t)(xs >> 8), (uint8_t)(xs & 0xFFu),
        (uint8_t)(xe >> 8), (uint8_t)(xe & 0xFFu),
    };
    const uint8_t raset[4] = {
        (uint8_t)(ys >> 8), (uint8_t)(ys & 0xFFu),
        (uint8_t)(ye >> 8), (uint8_t)(ye & 0xFFu),
    };

    lcd_write_cmd_data(ST7789_CASET, caset, sizeof caset);
    lcd_write_cmd_data(ST7789_RASET, raset, sizeof raset);
    lcd_write_cmd(ST7789_RAMWR);
}

static void lcd_write_pixels(const uint16_t *pixels, size_t count)
{
    spi_inst_t *const spi = hw_spi();

    gpio_put(BOARD_LCD_DC_PIN, 1);
    gpio_put(BOARD_LCD_CS_PIN, 0);
    spi_set_format(spi, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    spi_write16_blocking(spi, pixels, count);
    spi_set_format(spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_put(BOARD_LCD_CS_PIN, 1);
}

static void lcd_backlight(bool on)
{
    const bool level = BOARD_LCD_BL_ACTIVE_HIGH ? on : !on;
    gpio_put(BOARD_LCD_BL_PIN, level);
}

static void st7789_init_panel(void)
{
    lcd_hw_reset();
    lcd_write_cmd(ST7789_SWRESET);
    sleep_ms(150);
    lcd_write_cmd(ST7789_SLPOUT);
    sleep_ms(120);

    const uint8_t colmod = COLMOD_16BIT;
    lcd_write_cmd_data(ST7789_COLMOD, &colmod, 1);

    const uint8_t madctl = BOARD_ST7789_MADCTL;
    lcd_write_cmd_data(ST7789_MADCTL, &madctl, 1);

#if BOARD_ST7789_INVERT
    lcd_write_cmd(ST7789_INVON);
#else
    lcd_write_cmd(ST7789_INVOFF);
#endif

    lcd_write_cmd(ST7789_NORON);
    lcd_write_cmd(ST7789_DISPON);
    sleep_ms(20);
}

static void mark_dirty(uint8_t row)
{
    if (row < BOARD_TERM_ROWS) {
        s_dirty |= (1u << row);
    }
}

static void terminal_newline(void)
{
    s_cx = 0u;
    if ((uint16_t)s_cy + 1u < BOARD_TERM_ROWS) {
        s_cy++;
        return;
    }

    memmove(&s_cells[0][0], &s_cells[1][0],
            (size_t)(BOARD_TERM_ROWS - 1u) * BOARD_TERM_COLS);
    memset(s_cells[BOARD_TERM_ROWS - 1u], ' ', BOARD_TERM_COLS);
    s_dirty = (1u << BOARD_TERM_ROWS) - 1u;
}

static void render_glyph_row(uint8_t row)
{
    for (uint8_t col = 0u; col < BOARD_TERM_COLS; col++) {
        const uint8_t *const glyph = font_glyph(s_cells[row][col]);
        for (uint8_t gy = 0u; gy < BOARD_FONT_HEIGHT; gy++) {
            const uint8_t bits = glyph[gy];
            uint16_t *const dst =
                &s_line[(size_t)gy * BOARD_DISPLAY_WIDTH + (size_t)col * BOARD_FONT_WIDTH];
            for (uint8_t gx = 0u; gx < BOARD_FONT_WIDTH; gx++) {
                dst[gx] = (bits & (uint8_t)(1u << gx)) ? BOARD_TERM_FG_RGB565
                                                       : BOARD_TERM_BG_RGB565;
            }
        }
    }
}

void display_clear(uint16_t color)
{
    memset(s_cells, ' ', sizeof s_cells);
    s_cx = 0u;
    s_cy = 0u;

    for (size_t i = 0; i < (sizeof s_line / sizeof s_line[0]); i++) {
        s_line[i] = color;
    }

    lcd_set_window(0u, 0u, (uint16_t)(BOARD_DISPLAY_WIDTH - 1u),
                   (uint16_t)(BOARD_DISPLAY_HEIGHT - 1u));
    for (uint8_t row = 0u; row < BOARD_TERM_ROWS; row++) {
        lcd_write_pixels(s_line, BOARD_DISPLAY_WIDTH * BOARD_FONT_HEIGHT);
    }

    s_dirty = 0u;
}

void display_init(void)
{
    st7789_init_panel();
    display_clear(BOARD_TERM_BG_RGB565);
    lcd_backlight(true);
}

/**
 * @brief Store one printable glyph and advance the cursor, wrapping if needed.
 */
static void put_glyph(char c)
{
    if (s_cx >= BOARD_TERM_COLS) {
        terminal_newline();
    }
    if (s_cy >= BOARD_TERM_ROWS) {
        s_cy = (uint8_t)(BOARD_TERM_ROWS - 1u);
    }

    const uint8_t row = (s_cy < BOARD_TERM_ROWS) ? s_cy : (uint8_t)(BOARD_TERM_ROWS - 1u);
    const uint8_t col = (s_cx < BOARD_TERM_COLS) ? s_cx : (uint8_t)(BOARD_TERM_COLS - 1u);
    s_cells[row][col] = c;
    mark_dirty(row);

    if (s_cx < BOARD_TERM_COLS) {
        s_cx++;
    }
    if (s_cx >= BOARD_TERM_COLS) {
        terminal_newline();
    }
}

void display_putc(char c)
{
    if (c == '\r') {
        s_cx = 0u;
        return;
    }
    if (c == '\n') {
        terminal_newline();
        return;
    }
    if (c == '\b') {
        if (s_cx > 0u) {
            s_cx--;
        }
        return;
    }
    if (c == '\t') {
        uint8_t stop = (uint8_t)((s_cx + 4u) & ~3u);
        if (stop >= BOARD_TERM_COLS) {
            terminal_newline();
            return;
        }
        while (s_cx < stop) {
            put_glyph(' ');
        }
        return;
    }

    if ((unsigned char)c < 32u || (unsigned char)c > 126u) {
        c = '?';
    }

    put_glyph(c);
}

void display_write(const char *s, size_t n)
{
    if (s == NULL) {
        return;
    }
    for (size_t i = 0; i < n; i++) {
        display_putc(s[i]);
    }
}

void display_flush(void)
{
    uint32_t dirty = s_dirty;
    if (dirty == 0u) {
        return;
    }

    for (uint8_t row = 0u; row < BOARD_TERM_ROWS; row++) {
        if ((dirty & (1u << row)) == 0u) {
            continue;
        }
        render_glyph_row(row);
        const uint16_t y0 = (uint16_t)(row * BOARD_FONT_HEIGHT);
        const uint16_t y1 = (uint16_t)(y0 + BOARD_FONT_HEIGHT - 1u);
        lcd_set_window(0u, y0, (uint16_t)(BOARD_DISPLAY_WIDTH - 1u), y1);
        lcd_write_pixels(s_line, BOARD_DISPLAY_WIDTH * BOARD_FONT_HEIGHT);
    }

    s_dirty = 0u;
}

void display_blit_framebuffer(const uint8_t *rgb565)
{
    if (rgb565 == NULL) {
        return;
    }

    lcd_set_window(0u, 0u, (uint16_t)(BOARD_DISPLAY_WIDTH - 1u),
                   (uint16_t)(BOARD_DISPLAY_HEIGHT - 1u));
    lcd_write_pixels((const uint16_t *)rgb565,
                     (size_t)BOARD_DISPLAY_WIDTH * BOARD_DISPLAY_HEIGHT);
}
