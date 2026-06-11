#ifndef FREERTOS_H
#define FREERTOS_H

#include <stddef.h>
#include <stdint.h>

typedef int BaseType_t;
typedef unsigned int UBaseType_t;
typedef uint32_t TickType_t;

#define pdPASS              1
#define pdFAIL              0
#define pdTRUE              1
#define pdFALSE             0
#define pdMS_TO_TICKS(ms)   ((TickType_t)(ms))
#define portMAX_DELAY        ((TickType_t)UINT32_MAX)
#define portYIELD_FROM_ISR(value) ((void)(value))

#endif
