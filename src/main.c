/**
 * SPDX-License-Identifier: 0BSD
 * @file main.c
 * @brief FreeRTOS SMP application: UART boot-log capture and LCD terminal.
 *
 * UART_Rx_Task (core 0, high priority) blocks on the UART RX IRQ, drains the
 * hardware FIFO into the ring buffer, then re-enables the IRQ.
 *
 * Display_Task (core 1) wakes at BOARD_DISPLAY_FPS, consumes the ring, and
 * flushes dirty glyph rows. When Linux asserts FB_READY, spi_handover releases
 * the SPI bus and the task switches to blitting RK3576 framebuffers.
 *
 * All task TCBs, stacks, and buffers are statically allocated.
 */

#include "board_config.h"
#include "boot_control.h"
#include "display.h"
#include "hw_init.h"
#include "log_buffer.h"
#include "spi_handover.h"

#include "FreeRTOS.h"
#include "task.h"

#include "hardware/uart.h"

#include <stddef.h>
#include <stdint.h>

#define UART_TASK_STACK_SIZE      1024u
#define DISPLAY_TASK_STACK_SIZE   2048u
#define BOOT_TASK_STACK_SIZE      512u
#define UART_TASK_PRIORITY        (configMAX_PRIORITIES - 2)
#define DISPLAY_TASK_PRIORITY     (tskIDLE_PRIORITY + 2)
#define BOOT_TASK_PRIORITY        (tskIDLE_PRIORITY + 3)

#define DISPLAY_CHUNK_BYTES       128u
#define BOOT_POLL_MS              100u

static const char s_splash[] = "RP2350 boot logger\n";

static StackType_t s_uart_stack[UART_TASK_STACK_SIZE];
static StaticTask_t s_uart_tcb;
static TaskHandle_t s_uart_task;

static StackType_t s_display_stack[DISPLAY_TASK_STACK_SIZE];
static StaticTask_t s_display_tcb;
static TaskHandle_t s_display_task;

static StackType_t s_boot_stack[BOOT_TASK_STACK_SIZE];
static StaticTask_t s_boot_tcb;

static uint8_t s_fb_frame[BOARD_FB_SIZE_BYTES];

/* -------------------------------------------------------------------------- */
/* Static allocation hooks required by FreeRTOS                               */
/* -------------------------------------------------------------------------- */

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
    static StaticTask_t idle_tcb;
    static StackType_t idle_stack[configMINIMAL_STACK_SIZE];

    *ppxIdleTaskTCBBuffer = &idle_tcb;
    *ppxIdleTaskStackBuffer = idle_stack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize)
{
    static StaticTask_t timer_tcb;
    static StackType_t timer_stack[configTIMER_TASK_STACK_DEPTH];

    *ppxTimerTaskTCBBuffer = &timer_tcb;
    *ppxTimerTaskStackBuffer = timer_stack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

#if (defined(configNUMBER_OF_CORES) && (configNUMBER_OF_CORES > 1))
void vApplicationGetPassiveIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                          StackType_t **ppxIdleTaskStackBuffer,
                                          uint32_t *pulIdleTaskStackSize,
                                          BaseType_t xPassiveIdleTaskIndex)
{
    static StaticTask_t passive_tcb[configNUMBER_OF_CORES - 1];
    static StackType_t passive_stack[configNUMBER_OF_CORES - 1][configMINIMAL_STACK_SIZE];

    *ppxIdleTaskTCBBuffer = &passive_tcb[xPassiveIdleTaskIndex];
    *ppxIdleTaskStackBuffer = passive_stack[xPassiveIdleTaskIndex];
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}
#endif

/* -------------------------------------------------------------------------- */
/* UART RX IRQ -> task notify                                                 */
/* -------------------------------------------------------------------------- */

static void uart_rx_irq_notify(void)
{
    BaseType_t woken = pdFALSE;
    if (s_uart_task != NULL) {
        vTaskNotifyGiveFromISR(s_uart_task, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

/* -------------------------------------------------------------------------- */
/* Tasks                                                                      */
/* -------------------------------------------------------------------------- */

static void uart_rx_task(void *param)
{
    (void)param;

    hw_uart_set_rx_irq_callback(uart_rx_irq_notify);
    hw_uart_rx_irq_enable(true);

    for (;;) {
        (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        uart_inst_t *const uart = hw_uart();
        while (uart_is_readable(uart)) {
            const uint8_t c = (uint8_t)uart_getc(uart);
            log_buffer_push(c);
        }

        hw_uart_rx_irq_enable(true);
    }
}

static void boot_poll_task(void *param)
{
    (void)param;
    const TickType_t period = pdMS_TO_TICKS(BOOT_POLL_MS);

    for (;;) {
        boot_control_poll();
        spi_handover_poll();
        vTaskDelay(period);
    }
}

static void display_task(void *param)
{
    (void)param;

    uint8_t chunk[DISPLAY_CHUNK_BYTES];
    TickType_t last = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(1000u / BOARD_DISPLAY_FPS);

    for (;;) {
        vTaskDelayUntil(&last, period);

        if (spi_handover_logger_active()) {
            for (;;) {
                const size_t n = log_buffer_read(chunk, sizeof chunk);
                if (n == 0u) {
                    break;
                }
                display_write((const char *)chunk, n);
            }
            display_flush();
        } else if (spi_handover_receive_frame(s_fb_frame)) {
            display_blit_framebuffer(s_fb_frame);
        }
    }
}

static void create_tasks(void)
{
    s_uart_task = xTaskCreateStatic(uart_rx_task,
                                    "UART_Rx",
                                    UART_TASK_STACK_SIZE,
                                    NULL,
                                    UART_TASK_PRIORITY,
                                    s_uart_stack,
                                    &s_uart_tcb);

    s_display_task = xTaskCreateStatic(display_task,
                                       "Display",
                                       DISPLAY_TASK_STACK_SIZE,
                                       NULL,
                                       DISPLAY_TASK_PRIORITY,
                                       s_display_stack,
                                       &s_display_tcb);

    (void)xTaskCreateStatic(boot_poll_task,
                            "BootPoll",
                            BOOT_TASK_STACK_SIZE,
                            NULL,
                            BOOT_TASK_PRIORITY,
                            s_boot_stack,
                            &s_boot_tcb);

#if (defined(configUSE_CORE_AFFINITY) && (configUSE_CORE_AFFINITY == 1))
    vTaskCoreAffinitySet(s_uart_task, (UBaseType_t)(1u << 0));
    vTaskCoreAffinitySet(s_display_task, (UBaseType_t)(1u << 1));
#endif
}

int main(void)
{
    hw_init();
    boot_control_init();
    spi_handover_init();
    log_buffer_init();
    display_init();

    display_write(s_splash, sizeof s_splash - 1u);
    display_flush();

    create_tasks();
    vTaskStartScheduler();

    for (;;) {
    }
}
