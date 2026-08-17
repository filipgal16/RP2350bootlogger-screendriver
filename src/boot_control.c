/**
 * SPDX-License-Identifier: 0BSD
 * @file boot_control.c
 * @brief GPIO-driven RK3576 boot and power sequencing.
 */

#include "boot_control.h"

#include "board_config.h"

#include "hardware/gpio.h"
#include "pico/time.h"

static boot_state_t s_state = BOOT_STATE_MCU_INIT;
static bool s_cpu_pg_seen;
static absolute_time_t s_pg_deadline;
static bool s_pg_deadline_set;

static bool gpio_active(uint pin, bool active_high)
{
    const bool level = gpio_get(pin);
    return active_high ? level : !level;
}

void boot_control_init(void)
{
    gpio_init(BOARD_CPU_PWR_EN_PIN);
    gpio_set_dir(BOARD_CPU_PWR_EN_PIN, GPIO_OUT);
    gpio_put(BOARD_CPU_PWR_EN_PIN, BOARD_CPU_PWR_EN_ACTIVE_HIGH ? 1 : 0);

    gpio_init(BOARD_CPU_BOOT_PIN);
    gpio_set_dir(BOARD_CPU_BOOT_PIN, GPIO_OUT);
    gpio_put(BOARD_CPU_BOOT_PIN, BOARD_CPU_BOOT_ACTIVE_HIGH ? 0 : 1);

    gpio_init(BOARD_FB_READY_PIN);
    gpio_set_dir(BOARD_FB_READY_PIN, GPIO_IN);
    gpio_pull_down(BOARD_FB_READY_PIN);

    gpio_init(BOARD_CPU_PG_PIN);
    gpio_set_dir(BOARD_CPU_PG_PIN, GPIO_IN);
    gpio_pull_down(BOARD_CPU_PG_PIN);

    s_cpu_pg_seen = false;
    s_state = BOOT_STATE_CPU_POWER;
}

void boot_control_poll(void)
{
    switch (s_state) {
    case BOOT_STATE_MCU_INIT:
        break;

    case BOOT_STATE_CPU_POWER:
        gpio_put(BOARD_CPU_BOOT_PIN, BOARD_CPU_BOOT_ACTIVE_HIGH ? 1 : 0);
        s_state = BOOT_STATE_CPU_BOOTING;
        break;

    case BOOT_STATE_CPU_BOOTING:
        if (gpio_active(BOARD_CPU_PG_PIN, BOARD_CPU_PG_ACTIVE_HIGH)) {
            s_cpu_pg_seen = true;
            s_state = BOOT_STATE_UART_LOG;
            break;
        }
        if (!s_pg_deadline_set) {
            s_pg_deadline = make_timeout_time_ms(BOARD_CPU_PG_TIMEOUT_MS);
            s_pg_deadline_set = true;
        }
        if (time_reached(s_pg_deadline)) {
            s_cpu_pg_seen = false;
            s_state = BOOT_STATE_UART_LOG;
        }
        break;

    case BOOT_STATE_UART_LOG:
        if (gpio_active(BOARD_FB_READY_PIN, BOARD_FB_READY_ACTIVE_HIGH)) {
            s_state = BOOT_STATE_FB_READY;
        }
        break;

    case BOOT_STATE_FB_READY:
    case BOOT_STATE_RUNTIME:
        break;
    }
}

boot_state_t boot_control_state(void)
{
    return s_state;
}

bool boot_control_cpu_is_up(void)
{
    return s_cpu_pg_seen;
}

bool boot_control_fb_ready(void)
{
    return s_state >= BOOT_STATE_FB_READY;
}
