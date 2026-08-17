/**
 * SPDX-License-Identifier: 0BSD
 * @file boot_control.h
 * @brief RK3576 boot and power-sequencing GPIO for the RP2350 MCU.
 *
 * Implements the UART & GPIO interconnect role from the Flipper One spec:
 * the MCU holds CPU power, releases boot straps, and watches power-good before
 * allowing SPI framebuffer handover.
 */

#ifndef BOOT_CONTROL_H
#define BOOT_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BOOT_STATE_MCU_INIT = 0,
    BOOT_STATE_CPU_POWER,
    BOOT_STATE_CPU_BOOTING,
    BOOT_STATE_UART_LOG,
    BOOT_STATE_FB_READY,
    BOOT_STATE_RUNTIME,
} boot_state_t;

/**
 * @brief Configure boot/power GPIO and assert CPU hold.
 *
 * Call once from main before tasks start.
 */
void boot_control_init(void);

/**
 * @brief Advance the boot FSM (non-blocking).
 *
 * Poll from a task at ~10 Hz. Transitions to BOOT_STATE_FB_READY when
 * BOARD_FB_READY_PIN is asserted by the RK3576 Linux framebuffer driver.
 */
void boot_control_poll(void);

/** @return Current boot sequencer state. */
boot_state_t boot_control_state(void);

/** @return true once the CPU power-good line has been seen (or timed out on dev). */
bool boot_control_cpu_is_up(void);

/** @return true when Linux has signalled framebuffer driver readiness. */
bool boot_control_fb_ready(void);

#ifdef __cplusplus
}
#endif

#endif /* BOOT_CONTROL_H */
