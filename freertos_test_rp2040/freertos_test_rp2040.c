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
#include "semphr.h"

// tracing function
void vPrintHandleAndValue ( void *handle, uint32_t value )
{
    printf("handle=0x%X, value=%u\n", handle, value);
}

void vPrintHandle( void *handle )
{
    printf("handle=0x%X\n", handle);
}


// Priorities of our threads - higher numbers are higher priority
#define TASK_1_PRIORITY      ( tskIDLE_PRIORITY + 1UL )
#define TASK_2_PRIORITY      ( tskIDLE_PRIORITY + 2UL )

// Stack sizes of our threads in words (4 bytes)
#define TASK_1_STACK_SIZE configMINIMAL_STACK_SIZE
#define TASK_2_STACK_SIZE configMINIMAL_STACK_SIZE

TaskHandle_t task1_handle, task2_handle;

SemaphoreHandle_t xSemaphore1, xSemaphore2;

void task_1(__unused void *params);
void task_2(__unused void *params);

void task_1(__unused void *params) {

    uint32_t count = 0, core_id = 0xDEADBEE1;
    UBaseType_t pri = tskIDLE_PRIORITY, pri_base = tskIDLE_PRIORITY;


    xSemaphore1 = xSemaphoreCreateMutex();
    if( xSemaphore1 )
    {
        printf("task1 created mutex1.\n");
        if( xSemaphoreTake( xSemaphore1, ( TickType_t ) 10 ) == pdTRUE )
        {
            printf("task1 took mutex1.\n");

            xTaskCreate( task_2, "Thread2_core", TASK_2_STACK_SIZE, NULL, TASK_2_PRIORITY, &task2_handle );
            if( task2_handle )
            {
                printf("task1 created task2.\n");
            }
        }
    }

    xSemaphore2 = xSemaphoreCreateMutex();
    if( xSemaphore2 )
    {
        printf("task1 created mutex2.\n");
    }

    printf("task1 ");
    vPrintHandle( task1_handle );
    printf("task2 ");
    vPrintHandle( task2_handle );
    printf("mutex1 ");
    vPrintHandle( xSemaphore1 );
    printf("mutex2 ");
    vPrintHandle( xSemaphore2 );


    while(true) {

        count++;
        core_id = portGET_CORE_ID();
        pri = uxTaskPriorityGet( task1_handle );
        pri_base = uxTaskBasePriorityGet( task1_handle );

        printf("task1 on core %d, pri=%d, base_pri=%d, ct=%d\n", core_id, pri, pri_base, count);

        if( count > 4 )
        {
            if( xSemaphoreTake( xSemaphore2, ( TickType_t ) 10 ) )
            {
                printf("task1 took mutex2.\n");
                if( xSemaphoreGive( xSemaphore1 ) )
                {
                    printf("task1 gave mutex1.\n");
                }
            }
        }

        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

void task_2(__unused void *params) {

    uint32_t count = 0, core_id = 0xDEADBEE2;
    UBaseType_t pri = tskIDLE_PRIORITY, pri_base = tskIDLE_PRIORITY;

    while(true) {

        count++;
        core_id = portGET_CORE_ID();
        pri = uxTaskPriorityGet( task2_handle );
        pri_base = uxTaskBasePriorityGet( task2_handle );

        printf("task2 on core %d, pri=%d, base_pri=%d, ct=%d\n", core_id, pri, pri_base, count);

        if( count == 3)
        {
            if( xSemaphoreTake( xSemaphore1, ( TickType_t ) portMAX_DELAY ) == pdTRUE )
            {
                printf("task2 took mutex1.\n");
            }
        }

        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

int main( void )
{
    const char *rtos_name;

    stdio_init_all();

#if (configNUMBER_OF_CORES > 1)
    rtos_name = "FreeRTOS SMP";
    printf("Starting %s on both cores:\n", rtos_name);
#endif

    xTaskCreate(task_1, "Thread1_core", TASK_1_STACK_SIZE, NULL, TASK_1_PRIORITY, &task1_handle);

//#if configUSE_CORE_AFFINITY && configNUMBER_OF_CORES > 1
//    // task 1 on core 1, task 2 on core 0
//    vTaskCoreAffinitySet(task1_handle, 1 << 1);
//    vTaskCoreAffinitySet(task2_handle, 1 << 0);
//#endif

    vTaskStartScheduler();

    return 0;
}
