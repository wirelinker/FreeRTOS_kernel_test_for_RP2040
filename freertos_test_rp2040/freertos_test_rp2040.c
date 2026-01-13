/**
 * Copyright (c) 2022 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/timer.h"
#include "hardware/irq.h"

#ifdef CYW43_WL_GPIO_LED_PIN
#include "pico/cyw43_arch.h"
#endif

#include "FreeRTOS.h"
#include "task.h"

// Priorities of our threads - higher numbers are higher priority
#define MAIN_TASK_PRIORITY      ( tskIDLE_PRIORITY + 1UL )

// Stack sizes of our threads in words (4 bytes)
#define MAIN_TASK_STACK_SIZE configMINIMAL_STACK_SIZE

// Whether to flash the led on board
//#ifndef USE_LED
//#define USE_LED 1
//#endif

//#if USE_LED

// Whether to busy wait in the led thread
//#ifndef LED_BUSY_WAIT
//#define LED_BUSY_WAIT 1
//#endif

// Delay between led blinking
//#define LED_DELAY_MS 2000

// Turn led on or off
//static void pico_set_led(bool led_on) {
//#if defined PICO_DEFAULT_LED_PIN
//    gpio_put(PICO_DEFAULT_LED_PIN, led_on);
//#elif defined(CYW43_WL_GPIO_LED_PIN)
//    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, led_on);
//#endif
//}

// Initialise led
//static void pico_init_led(void) {
//#if defined PICO_DEFAULT_LED_PIN
//    gpio_init(PICO_DEFAULT_LED_PIN);
//    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
//#elif defined(CYW43_WL_GPIO_LED_PIN)
//    hard_assert(cyw43_arch_init() == PICO_OK);
//    pico_set_led(false); // make sure cyw43 is started
//#endif
//}

//void blink_task(__unused void *params) {
//    bool on = false;
//    printf("blink_task starts\n");
//    pico_init_led();
//    while (true) {
//#if configNUMBER_OF_CORES > 1
//        static int last_core_id = -1;
//        if (portGET_CORE_ID() != last_core_id) {
//            last_core_id = portGET_CORE_ID();
//            printf("blink task is on core %d\n", last_core_id);
//        }
//#endif
//        pico_set_led(on);
//        on = !on;
//
//#if LED_BUSY_WAIT
//        // You shouldn't usually do this. We're just keeping the thread busy,
//        // experiment with BLINK_TASK_PRIORITY and LED_BUSY_WAIT to see what happens
//        // if BLINK_TASK_PRIORITY is higher than TEST_TASK_PRIORITY main_task won't get any free time to run
//        // unless configNUMBER_OF_CORES > 1
//        busy_wait_ms(LED_DELAY_MS);
//#else
//        sleep_ms(LED_DELAY_MS);
//#endif
//    }
//}

//#endif // USE_LED


// Timer Alarm
// Use alarm 0
#define ALARM_NUM 0
#define ALARM_IRQ timer_hardware_alarm_get_irq_num(timer_hw, ALARM_NUM)
static void alarm_in_us(uint32_t delay_us); 
static volatile bool alarm_fired;
static void alarm_irq(void) {
    // Clear the alarm irq
    hw_clear_bits(&timer_hw->intr, 1u << ALARM_NUM);

    // Alarm 0 has fired
    //printf("Alarm IRQ fired\n");
    alarm_fired = true;
    // Set 1 sec alarm again.
    alarm_in_us(1000000);
}

static void alarm_in_us(uint32_t delay_us) {
    // Enable the interrupt for our alarm (the timer outputs 4 alarm irqs)
    hw_set_bits(&timer_hw->inte, 1u << ALARM_NUM);
    // Set irq handler for alarm irq
    irq_set_exclusive_handler(ALARM_IRQ, alarm_irq);
    // Enable the alarm irq
    irq_set_enabled(ALARM_IRQ, true);
    // Enable interrupt in block and at processor

    // Alarm is only 32 bits so if trying to delay more
    // than that need to be careful and keep track of the upper
    // bits
    uint64_t target = timer_hw->timerawl + delay_us;

    // Write the lower 32 bits of the target time to the alarm which
    // will arm it
    timer_hw->alarm[ALARM_NUM] = (uint32_t) target;
}


void task_test_1(__unused void *params) {

    int count = 0, timer_irq_count = 0;
    int last_core_id = -1;

    alarm_fired = false;
    // set 1 sec alarm
    alarm_in_us(1000000);

    while(true) {
#if configNUMBER_OF_CORES > 1
        if (portGET_CORE_ID() != last_core_id) {
            last_core_id = portGET_CORE_ID();
            printf("task 1 is on core %d\n", last_core_id);
        }
#endif
        printf("Hello from task 1, count=%u\n", count++);
        vTaskDelay(500);

        // check for alarm was fired
        if(alarm_fired)
        {
            alarm_fired = false;
            timer_irq_count++;
            printf("alarm fired %d times.\n", timer_irq_count);
        }
    }
}

void task_test_2(__unused void *params) {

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
    TaskHandle_t task1, task2;

    stdio_init_all();

#if (configNUMBER_OF_CORES > 1)
    rtos_name = "FreeRTOS SMP";
    printf("Starting %s on both cores:\n", rtos_name);
#endif

    xTaskCreate(task_test_1, "Thread1_core", MAIN_TASK_STACK_SIZE, NULL, MAIN_TASK_PRIORITY, &task1);
    xTaskCreate(task_test_2, "Thread2_core", MAIN_TASK_STACK_SIZE, NULL, MAIN_TASK_PRIORITY, &task2);

#if configUSE_CORE_AFFINITY && configNUMBER_OF_CORES > 1
    // task 1 on core 1, task 2 on core 0
    vTaskCoreAffinitySet(task1, 1 << 1);
    vTaskCoreAffinitySet(task2, 1 << 0);
#endif

    vTaskStartScheduler();

    return 0;
}
