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


TaskHandle_t task1_handle, task2_handle, task3_handle, task4_handle;

uint32_t task1_event_val = 0, task2_event_val = 0, task3_event_val = 0, task4_event_val = 0;

void vGetEventItemValue( void *handle, uint32_t value )
{

    if(handle == task1_handle)
    {
        task1_event_val = value;
    }
    if(handle == task2_handle)
    {
        task2_event_val = value;
    }
    if(handle == task3_handle)
    {
        task3_event_val = value;
    }
    if(handle == task4_handle)
    {
        task4_event_val = value;
    }

}

void vPrintTaskHandle( void * xTaskHandle)
{
    printf(" handle=0x%X\n", xTaskHandle);
}

// Priorities of our threads - higher numbers are higher priority
#define TASK_1_PRIORITY_OTHER_THAN_ORIGINAL ( tskIDLE_PRIORITY + 2UL )
#define TASK_1_PRIORITY            ( tskIDLE_PRIORITY + 1UL )
#define TASK_2_PRIORITY            ( tskIDLE_PRIORITY + 4UL )
#define TASK_3_PRIORITY            ( tskIDLE_PRIORITY + 3UL )
#define TASK_4_PRIORITY            ( tskIDLE_PRIORITY + 3UL )

// Stack sizes of our threads in words (4 bytes)
#define TASK_1_STACK_SIZE configMINIMAL_STACK_SIZE
#define TASK_2_STACK_SIZE configMINIMAL_STACK_SIZE
#define TASK_3_STACK_SIZE configMINIMAL_STACK_SIZE
#define TASK_4_STACK_SIZE configMINIMAL_STACK_SIZE


SemaphoreHandle_t xSemaphore1;
SemaphoreHandle_t xSemaphore2;

void task_1(__unused void *params);
void task_2(__unused void *params);
void task_3(__unused void *params);
void task_4(__unused void *params);

void task_1(__unused void *params) {

    uint32_t count = 0, core_id = 0xDEADBEE1;
    UBaseType_t pri = tskIDLE_PRIORITY, pri_base = tskIDLE_PRIORITY;

    xSemaphore1 = xSemaphoreCreateMutex();
    if( xSemaphore1 )
    {
        printf("task1 created mutex1.\n");

        if( xSemaphoreTake( xSemaphore1, ( TickType_t ) 0 ) == pdTRUE )
        {
            printf("task1 took mutex1.\n");

            xTaskCreate(task_2, "Thread2_core", TASK_2_STACK_SIZE, NULL, TASK_2_PRIORITY, &task2_handle);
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

        xTaskCreate(task_3, "Thread3_core", TASK_3_STACK_SIZE, NULL, TASK_3_PRIORITY, &task3_handle);
        if( task3_handle )
        {
            printf("task1 created task3.\n");
        }

        xTaskCreate(task_4, "Thread4_core", TASK_4_STACK_SIZE, NULL, TASK_4_PRIORITY, &task4_handle);
        if( task4_handle )
        {
            printf("task1 created task4.\n");
        }
    }

    printf("task1 ");
    vPrintTaskHandle((uint32_t *) task1_handle);
    printf("task2 ");
    vPrintTaskHandle((uint32_t *) task2_handle);
    printf("task3 ");
    vPrintTaskHandle((uint32_t *) task3_handle);
    printf("task4 ");
    vPrintTaskHandle((uint32_t *) task4_handle);
    printf("mutex1 ");
    vPrintTaskHandle((uint32_t *) xSemaphore1);
    printf("mutex2 ");
    vPrintTaskHandle((uint32_t *) xSemaphore2);

    while(true) {

        vTaskDelay(500);
        count++;

        core_id = portGET_CORE_ID();
        pri = uxTaskPriorityGet(task1_handle);
        pri_base = uxTaskBasePriorityGet(task1_handle);

        printf("task1 on core %d, pri=%d, base_pri=%d, evt_val=%u, ct=%u\n", core_id, pri, pri_base, task1_event_val, count);

        if(count == 2)
        {
            vTaskPrioritySet( task1_handle, TASK_1_PRIORITY_OTHER_THAN_ORIGINAL );
            printf("task1 set priority = %d.\n", TASK_1_PRIORITY_OTHER_THAN_ORIGINAL );
        }

        if(count == 3)
        {
            printf("task1 try to take mutex[2] and block indefinitely.\n");
            if( xSemaphoreTake( xSemaphore2, portMAX_DELAY ) == pdTRUE )
            {
                printf("task1 take mutex[2] success\n");
                if( xSemaphoreGive( xSemaphore1 ) == pdTRUE )
                {
                    printf("task1 gave mutex[1]\n");
                }
            }
            else
            {
                printf("task1 take mutex[2] failed\n");
            }
        }
    }
}

void task_2(__unused void *params) {

    uint32_t count = 0, core_id = 0xDEADBEE2;
    UBaseType_t pri = tskIDLE_PRIORITY, pri_base = tskIDLE_PRIORITY;

    while(true) {

        vTaskDelay(500);
        count++;

        core_id = portGET_CORE_ID();
        pri = uxTaskPriorityGet(task2_handle);
        pri_base = uxTaskBasePriorityGet(task2_handle);

        printf("task2 on core %d, pri=%d, base_pri=%d, evt_val=%u, ct=%u\n", core_id, pri, pri_base, task2_event_val, count);

        if(count == 1)
        {
            printf("task2 take mutex1] try\n");
            /* try to take mutext1 and block indefinitely. */
            if( xSemaphoreTake( xSemaphore1, ( portMAX_DELAY ) ) == pdTRUE )
            {
                printf("task2 take mutex[1] success\n");
            }
            else
            {
                printf("task2 take mutex[1] failed\n");
            }
        }
    }
}

void task_3(__unused void *params) {

    uint32_t count = 0, core_id = 0xDEADBEE3;
    UBaseType_t pri = tskIDLE_PRIORITY, pri_base = tskIDLE_PRIORITY;

    while(true) {

        count++;

        core_id = portGET_CORE_ID();
        pri = uxTaskPriorityGet(task3_handle);
        pri_base = uxTaskBasePriorityGet(task3_handle);

        printf("task3 on core %d, pri=%d, base_pri=%d, evt_val=%u, ct=%u\n", core_id, pri, pri_base, task3_event_val, count);

        printf("task3 take mutex[2] try\n");
        /* take mutex[2] and block wait for 1000 ticks. */
        if( xSemaphoreTake( xSemaphore2, 1000 ) == pdTRUE )
        {
            printf("task3 take mutex[2] success\n");
            // try to take mutex[1] and block wait for 500ms
            printf("task3 take mutex[1] try\n");
            if( xSemaphoreTake( xSemaphore1, ( TickType_t ) 500 ) == pdTRUE )
            {
                printf("task3 take mutex[1] success\n");
            }
            else
            {
                printf("task3 take mutex[1] failed\n");
            }

            // release mutex[2]
            if( xSemaphoreGive( xSemaphore2 ) == pdTRUE )
            {
                printf("task3 gave mutex[2]\n");
            }
        }
        else
        {
            printf("task3 take mutex[2] failed\n");
        }
    }
}

void task_4(__unused void *params) {

    uint32_t count = 0, core_id = 0xDEADBEE4;
    UBaseType_t pri = tskIDLE_PRIORITY, pri_base = tskIDLE_PRIORITY;

    while(true) {

        count++;

        core_id = portGET_CORE_ID();
        pri = uxTaskPriorityGet(task4_handle);
        pri_base = uxTaskBasePriorityGet(task4_handle);

        printf("task4 on core %d, pri=%d, base_pri=%d, evt_val=%u, ct=%u\n", core_id, pri, pri_base, task4_event_val, count);

        printf("task4 take mutex[2] try\n");
        /* take mutex and block 1000 ticks. */
        if( xSemaphoreTake( xSemaphore2, 1000 ) == pdTRUE )
        {
            printf("task4 take mutex[2] success\n");
            // try to take mutex[1] and block wait for 500ms
            printf("task4 take mutex[1] try\n");
            if( xSemaphoreTake( xSemaphore1, ( TickType_t ) 500 ) == pdTRUE )
            {
                printf("task4 take mutex[1] success\n");
            }
            else
            {
                printf("task4 take mutex[1] failed\n");
            }

            if( xSemaphoreGive( xSemaphore2 ) == pdTRUE )
            {
                printf("task4 gave mutex[2]\n");
            }
        }
        else
        {
            printf("task4 take mutex[2] failed\n");
        }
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
    if(task1_handle)
    {
        printf("task1 created.\n");
    }

    vTaskStartScheduler();

    return 0;
}
