#ifndef TASK_H
#define TASK_H

#include "FreeRTOS.h"

typedef void *TaskHandle_t;
typedef void (*TaskFunction_t)(void *);

BaseType_t xTaskCreate(
    TaskFunction_t task,
    const char *name,
    uint16_t stack_depth,
    void *argument,
    UBaseType_t priority,
    TaskHandle_t *handle);
TickType_t xTaskGetTickCount(void);
void vTaskDelay(TickType_t ticks);
void vTaskDelayUntil(TickType_t *last_wake, TickType_t period);
void vTaskStartScheduler(void);

#endif
