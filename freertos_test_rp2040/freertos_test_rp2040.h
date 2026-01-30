#ifndef INC_FREERTOS_TEST_RP2040_H
#define INC_FREERTOS_TEST_RP2040_H

void vGetEventItemValue( void *handle, uint32_t value );
#define traceENTER_uxTaskPriorityGet( xTask ) vGetEventItemValue( xTask, ( uint32_t ) xTask->xEventListItem.xItemValue )

void vPrintTaskHandle( void *xTaskHandle);

#endif /* INC_FREERTOS_TEST_RP2040_H */
