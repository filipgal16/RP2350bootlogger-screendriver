/**
 * SPDX-License-Identifier: 0BSD
 * @file log_buffer.c
 * @brief Static spinlock-protected ring buffer for UART boot logs.
 */

#include "log_buffer.h"

#include "board_config.h"

#include "hardware/sync.h"

#if (BOARD_LOG_BUFFER_SIZE & (BOARD_LOG_BUFFER_SIZE - 1u)) != 0u
#error "BOARD_LOG_BUFFER_SIZE must be a power of two"
#endif

#define LOG_BUFFER_MASK (BOARD_LOG_BUFFER_SIZE - 1u)

static uint8_t s_storage[BOARD_LOG_BUFFER_SIZE];
static uint32_t s_head;
static uint32_t s_tail;
static uint32_t s_overflow;
static spin_lock_t *s_lock;

void log_buffer_init(void)
{
    const uint lock_num = spin_lock_claim_unused(true);
    s_lock = spin_lock_instance(lock_num);
    s_head = 0u;
    s_tail = 0u;
    s_overflow = 0u;
}

static void push_locked(uint8_t c)
{
    const uint32_t next = (s_head + 1u) & LOG_BUFFER_MASK;
    if (next == s_tail) {
        /* Full: drop the oldest byte so the producer never blocks. */
        s_tail = (s_tail + 1u) & LOG_BUFFER_MASK;
        s_overflow++;
    }
    s_storage[s_head] = c;
    s_head = next;
}

void log_buffer_push(uint8_t c)
{
    const uint32_t irq = spin_lock_blocking(s_lock);
    push_locked(c);
    spin_unlock(s_lock, irq);
}

void log_buffer_push_from_isr(uint8_t c)
{
    log_buffer_push(c);
}

bool log_buffer_pop(uint8_t *c)
{
    if (c == NULL) {
        return false;
    }

    bool got = false;
    const uint32_t irq = spin_lock_blocking(s_lock);
    if (s_head != s_tail) {
        *c = s_storage[s_tail];
        s_tail = (s_tail + 1u) & LOG_BUFFER_MASK;
        got = true;
    }
    spin_unlock(s_lock, irq);
    return got;
}

size_t log_buffer_read(uint8_t *dst, size_t max)
{
    if (dst == NULL || max == 0u) {
        return 0u;
    }

    size_t n = 0u;
    const uint32_t irq = spin_lock_blocking(s_lock);
    while (n < max && s_head != s_tail) {
        dst[n++] = s_storage[s_tail];
        s_tail = (s_tail + 1u) & LOG_BUFFER_MASK;
    }
    spin_unlock(s_lock, irq);
    return n;
}

size_t log_buffer_capacity(void)
{
    return (size_t)LOG_BUFFER_MASK;
}

size_t log_buffer_used(void)
{
    const uint32_t irq = spin_lock_blocking(s_lock);
    const size_t used = (size_t)((s_head - s_tail) & LOG_BUFFER_MASK);
    spin_unlock(s_lock, irq);
    return used;
}

size_t log_buffer_free(void)
{
    return log_buffer_capacity() - log_buffer_used();
}

uint32_t log_buffer_overflow_count(void)
{
    const uint32_t irq = spin_lock_blocking(s_lock);
    const uint32_t count = s_overflow;
    spin_unlock(s_lock, irq);
    return count;
}
