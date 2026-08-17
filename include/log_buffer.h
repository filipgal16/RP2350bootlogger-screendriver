/**
 * SPDX-License-Identifier: 0BSD
 * @file log_buffer.h
 * @brief Thread-safe UART character ring buffer.
 *
 * Single producer (UART receive task or ISR) and single consumer (display
 * task). Storage is a static array; this module never calls malloc/free.
 * When the buffer is full the oldest byte is overwritten and an overflow
 * counter is incremented so the producer never blocks.
 */

#ifndef LOG_BUFFER_H
#define LOG_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise the ring to empty.
 *
 * Must be called once from main before tasks start. Claims a Pico spinlock
 * used to serialise producer/consumer access across both RP2350 cores.
 */
void log_buffer_init(void);

/**
 * @brief Push one byte into the ring.
 *
 * If the ring is full the oldest unread byte is discarded.
 *
 * @param c Byte to store.
 */
void log_buffer_push(uint8_t c);

/**
 * @brief ISR-safe alias of log_buffer_push().
 *
 * The same spinlock is used; safe to call from a UART IRQ if the receive
 * path is later moved into the ISR.
 *
 * @param c Byte to store.
 */
void log_buffer_push_from_isr(uint8_t c);

/**
 * @brief Pop one byte.
 *
 * @param[out] c Destination; not written if the ring is empty.
 * @return true if a byte was popped.
 */
bool log_buffer_pop(uint8_t *c);

/**
 * @brief Copy up to @p max bytes into @p dst.
 *
 * @param dst Output buffer (must hold @p max bytes).
 * @param max Maximum number of bytes to copy.
 * @return Number of bytes actually copied.
 */
size_t log_buffer_read(uint8_t *dst, size_t max);

/** @return Usable capacity in bytes (one slot is reserved to distinguish full/empty). */
size_t log_buffer_capacity(void);

/** @return Number of bytes currently stored. */
size_t log_buffer_used(void);

/** @return Free slots remaining. */
size_t log_buffer_free(void);

/** @return Count of bytes discarded because the ring was full. */
uint32_t log_buffer_overflow_count(void);

#ifdef __cplusplus
}
#endif

#endif /* LOG_BUFFER_H */
