/**
 * SPDX-License-Identifier: 0BSD
 * @file spi_handover.h
 * @brief SPI bus ownership transition: boot logger -> RK3576 framebuffer slave.
 *
 * During boot the RP2350 is SPI master and renders a text terminal to the
 * panel. When Linux signals readiness, the MCU tri-states panel CS, releases
 * the bus, and receives RGB565 frames from the RK3576 over the same SPI link.
 */

#ifndef SPI_HANDOVER_H
#define SPI_HANDOVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SPI_MODE_BOOT_LOGGER = 0,
    SPI_MODE_HANDOVER,
    SPI_MODE_FRAMEBUFFER,
} spi_mode_t;

/** @brief Initialise handover state (boot-logger mode). */
void spi_handover_init(void);

/**
 * @brief Poll for FB_READY and perform the bus transition when requested.
 *
 * @return true if a mode change occurred this call.
 */
bool spi_handover_poll(void);

/** @return Current SPI ownership mode. */
spi_mode_t spi_handover_mode(void);

/** @return false once handover completes; display terminal must stop flushing. */
bool spi_handover_logger_active(void);

/**
 * @brief Non-blocking receive of one RGB565 framebuffer from the RK3576.
 *
 * Only valid in SPI_MODE_FRAMEBUFFER. Returns false until a full frame arrives.
 *
 * @param[out] out  Destination buffer (must hold BOARD_FB_SIZE_BYTES).
 * @return true when @p out contains a complete frame.
 */
bool spi_handover_receive_frame(uint8_t *out);

#ifdef __cplusplus
}
#endif

#endif /* SPI_HANDOVER_H */
