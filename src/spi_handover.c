/**
 * SPDX-License-Identifier: 0BSD
 * @file spi_handover.c
 * @brief SPI master (boot logger) to slave (framebuffer receiver) transition.
 */

#include "spi_handover.h"

#include "board_config.h"
#include "boot_control.h"
#include "hw_init.h"

#include "hardware/gpio.h"
#include "hardware/spi.h"

#include <string.h>

static spi_mode_t s_mode = SPI_MODE_BOOT_LOGGER;

/** RGB565 frame staging buffer (static, never malloc). */
static uint8_t s_fb_storage[BOARD_FB_SIZE_BYTES];
static size_t s_fb_received;

static void panel_cs_release(void)
{
    gpio_put(BOARD_LCD_CS_PIN, 1);
    gpio_set_dir(BOARD_LCD_CS_PIN, GPIO_IN);
    gpio_disable_pulls(BOARD_LCD_CS_PIN);
}

static void panel_cs_reclaim(void)
{
    gpio_init(BOARD_LCD_CS_PIN);
    gpio_set_dir(BOARD_LCD_CS_PIN, GPIO_OUT);
    gpio_put(BOARD_LCD_CS_PIN, 1);
}

static void spi_enter_slave(void)
{
    spi_inst_t *const spi = hw_spi();

    spi_deinit(spi);
    gpio_set_function(BOARD_SPI_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(BOARD_SPI_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_set_function(BOARD_SPI_MISO_PIN, GPIO_FUNC_SPI);

    spi_init(spi, 40000000u);
    spi_set_slave(spi, true);
    spi_set_format(spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}

void spi_handover_init(void)
{
    s_mode = SPI_MODE_BOOT_LOGGER;
    s_fb_received = 0u;
}

bool spi_handover_poll(void)
{
    if (s_mode != SPI_MODE_BOOT_LOGGER) {
        return false;
    }
    if (!boot_control_fb_ready()) {
        return false;
    }

    s_mode = SPI_MODE_HANDOVER;
    panel_cs_release();
    spi_enter_slave();
    s_fb_received = 0u;
    s_mode = SPI_MODE_FRAMEBUFFER;
    return true;
}

spi_mode_t spi_handover_mode(void)
{
    return s_mode;
}

bool spi_handover_logger_active(void)
{
    return s_mode == SPI_MODE_BOOT_LOGGER;
}

bool spi_handover_receive_frame(uint8_t *out)
{
    if (s_mode != SPI_MODE_FRAMEBUFFER || out == NULL) {
        return false;
    }

    spi_inst_t *const spi = hw_spi();
    while (s_fb_received < BOARD_FB_SIZE_BYTES && spi_is_readable(spi)) {
        spi_read_blocking(spi, 0, &s_fb_storage[s_fb_received], 1u);
        s_fb_received++;
    }

    if (s_fb_received >= BOARD_FB_SIZE_BYTES) {
        memcpy(out, s_fb_storage, BOARD_FB_SIZE_BYTES);
        s_fb_received = 0u;
        return true;
    }

    return false;
}

/** Reserved for a future Linux-side re-boot path. */
void spi_handover_reclaim_logger(void)
{
    if (s_mode == SPI_MODE_BOOT_LOGGER) {
        return;
    }

    spi_inst_t *const spi = hw_spi();
    spi_deinit(spi);
    panel_cs_reclaim();
    hw_spi_reinit_master();
    s_mode = SPI_MODE_BOOT_LOGGER;
    s_fb_received = 0u;
}
