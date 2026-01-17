#ifndef INC_FREERTOS_TEST_RP2040_H
#define INC_FREERTOS_TEST_RP2040_H

void vGetEventItemValue( uint32_t value);
#define traceENTER_uxTaskPriorityGet( xTask ) vGetEventItemValue( ( uint32_t ) xTask->xEventListItem.xItemValue )

void vPrintTaskHandle( void *xTaskHandle);

#endif /* INC_FREERTOS_TEST_RP2040_H */
