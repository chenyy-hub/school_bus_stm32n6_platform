#ifndef SCHOOL_BUS_HEALTH_MONITOR_H
#define SCHOOL_BUS_HEALTH_MONITOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "driver_status.h"

#define HEALTH_MAX_TASKS 8U

typedef struct {
    const char *name;
    uint32_t timeout_ms;
    uint32_t last_heartbeat_ms;
    bool critical;
    bool registered;
} health_task_t;

typedef struct {
    health_task_t tasks[HEALTH_MAX_TASKS];
    size_t count;
} health_monitor_t;

void health_monitor_init(health_monitor_t *monitor);
driver_status_t health_monitor_register(
    health_monitor_t *monitor, const char *name, uint32_t timeout_ms, bool critical);
driver_status_t health_monitor_heartbeat(
    health_monitor_t *monitor, const char *name, uint32_t timestamp_ms);
bool health_monitor_all_critical_healthy(
    const health_monitor_t *monitor, uint32_t now_ms, const char **failed_task);

#endif
