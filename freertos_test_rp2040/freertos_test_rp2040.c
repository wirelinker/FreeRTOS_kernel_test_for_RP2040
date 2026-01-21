/**
 * Copyright (c) 2022 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"

#ifdef CYW43_WL_GPIO_LED_PIN
#include "pico/cyw43_arch.h"
#endif

#include "FreeRTOS.h"
#include "task.h"


void vPrintHandleAndValue ( void *handle, uint32_t value )
{
    printf("handle=0x%X, value=%u", handle, value);
}



// Priorities of our threads - higher numbers are higher priority
#define TASK_1_PRIORITY      ( tskIDLE_PRIORITY + 1UL )
#define TASK_2_PRIORITY      ( tskIDLE_PRIORITY + 1UL )

// Stack sizes of our threads in words (4 bytes)
#define TASK_1_STACK_SIZE configMINIMAL_STACK_SIZE
#define TASK_2_STACK_SIZE configMINIMAL_STACK_SIZE


void task_1(__unused void *params) {

    int count = 0;
    int last_core_id = -1;

    while(true) {
#if configNUMBER_OF_CORES > 1
        if (portGET_CORE_ID() != last_core_id) {
            last_core_id = portGET_CORE_ID();
            printf("task 1 is on core %d\n", last_core_id);
        }
#endif
        printf("Hello from task 1, count=%u\n", count++);
        vTaskDelay(500);
    }
}

void task_2(__unused void *params) {

    int count = 0;
    int last_core_id = -1;

    while(true) {
#if configNUMBER_OF_CORES > 1
        if (portGET_CORE_ID() != last_core_id) {
            last_core_id = portGET_CORE_ID();
            printf("task 2 is on core %d\n", last_core_id);
        }
#endif
        printf("Hello from task 2, count=%u\n", count++);
        vTaskDelay(1000);
    }
}

int main( void )
{
    const char *rtos_name;
    TaskHandle_t task1_handle, task2_handle;

    stdio_init_all();

#if (configNUMBER_OF_CORES > 1)
    rtos_name = "FreeRTOS SMP";
    printf("Starting %s on both cores:\n", rtos_name);
#endif

    xTaskCreate(task_1, "Thread1_core", TASK_1_STACK_SIZE, NULL, TASK_1_PRIORITY, &task1_handle);
    xTaskCreate(task_2, "Thread2_core", TASK_2_STACK_SIZE, NULL, TASK_2_PRIORITY, &task2_handle);

#if configUSE_CORE_AFFINITY && configNUMBER_OF_CORES > 1
    // task 1 on core 1, task 2 on core 0
    vTaskCoreAffinitySet(task1_handle, 1 << 1);
    vTaskCoreAffinitySet(task2_handle, 1 << 0);
#endif

    vTaskStartScheduler();

    return 0;
}
