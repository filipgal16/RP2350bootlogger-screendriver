/**
 * @file FreeRTOSConfig.h
 * @brief FreeRTOS SMP configuration for the RP2350 boot logger.
 *
 * Derived from the Raspberry Pi pico-examples FreeRTOS common config.
 * SPDX-License-Identifier: BSD-3-Clause
 * Copyright (c) Raspberry Pi (Trading) Ltd.
 *
 * Static allocation only. Dual-core SMP with core affinity.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* Scheduler */
#define configUSE_PREEMPTION                     1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0
#define configUSE_TICKLESS_IDLE                  0
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#define configTICK_RATE_HZ                       ((TickType_t)1000)
#define configMAX_PRIORITIES                     32
#define configMINIMAL_STACK_SIZE                 ((configSTACK_DEPTH_TYPE)512)
#define configMAX_TASK_NAME_LEN                  16
#define configUSE_16_BIT_TICKS                   0
#define configIDLE_SHOULD_YIELD                  1
#define configUSE_TASK_NOTIFICATIONS             1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES    1
#define configUSE_TIME_SLICING                   1
#define configUSE_NEWLIB_REENTRANT               0
#define configENABLE_BACKWARD_COMPATIBILITY      0
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS  5
#define configSTACK_DEPTH_TYPE                   uint32_t
#define configMESSAGE_BUFFER_LENGTH_TYPE         size_t

/* Synchronisation */
#define configUSE_MUTEXES                        1
#define configUSE_RECURSIVE_MUTEXES              0
#define configUSE_COUNTING_SEMAPHORES            1
#define configUSE_QUEUE_SETS                     0
#define configQUEUE_REGISTRY_SIZE                0
#define configUSE_APPLICATION_TASK_TAG           0

/* Memory: static TCBs/stacks only; log and frame buffers are module-static. */
#define configSUPPORT_STATIC_ALLOCATION          1
#define configSUPPORT_DYNAMIC_ALLOCATION         0
#define configAPPLICATION_ALLOCATED_HEAP         0
#define configTOTAL_HEAP_SIZE                    0
#define configKERNEL_PROVIDED_STATIC_MEMORY      0

/* Hooks / stats */
#define configCHECK_FOR_STACK_OVERFLOW           0
#define configUSE_MALLOC_FAILED_HOOK             0
#define configUSE_DAEMON_TASK_STARTUP_HOOK       0
#define configGENERATE_RUN_TIME_STATS            0
#define configUSE_TRACE_FACILITY                 0
#define configUSE_STATS_FORMATTING_FUNCTIONS     0

/* Co-routines */
#define configUSE_CO_ROUTINES                    0
#define configMAX_CO_ROUTINE_PRIORITIES          1

/* Software timers (static timer task memory provided in main.c). */
#define configUSE_TIMERS                         1
#define configTIMER_TASK_PRIORITY                (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH                 8
#define configTIMER_TASK_STACK_DEPTH             1024

/* The RP2350 GCC port defines FREE_RTOS_KERNEL_SMP=1 when linked. */
#if FREE_RTOS_KERNEL_SMP
#ifndef configNUMBER_OF_CORES
#define configNUMBER_OF_CORES                    2
#endif
#define configNUM_CORES                          configNUMBER_OF_CORES
#define configTICK_CORE                          0
#define configRUN_MULTIPLE_PRIORITIES            1
#if (configNUMBER_OF_CORES > 1)
#define configUSE_CORE_AFFINITY                  1
#endif
#define configUSE_PASSIVE_IDLE_HOOK              0
#endif

/* RP2040 / RP2350 Pico SDK interop */
#define configSUPPORT_PICO_SYNC_INTEROP          1
#define configSUPPORT_PICO_TIME_INTEROP          1

#include <assert.h>
#define configASSERT(x)                          assert(x)

#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      0
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_vTaskDelayUntil                  1
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_xTaskGetCurrentTaskHandle        1
#define INCLUDE_uxTaskGetStackHighWaterMark      1
#define INCLUDE_xTaskGetIdleTaskHandle           1
#define INCLUDE_eTaskGetState                    1
#define INCLUDE_xTimerPendFunctionCall           1
#define INCLUDE_xTaskAbortDelay                  0
#define INCLUDE_xTaskGetHandle                   1
#define INCLUDE_xTaskResumeFromISR               1
#define INCLUDE_xQueueGetMutexHolder             0

/* RP2350 Cortex-M33 (this firmware does not target RISC-V). */
#define configENABLE_MPU                         0
#define configENABLE_TRUSTZONE                   0
#define configRUN_FREERTOS_SECURE_ONLY           1
#define configENABLE_FPU                         1
#define configMAX_SYSCALL_INTERRUPT_PRIORITY     16

#endif /* FREERTOS_CONFIG_H */
