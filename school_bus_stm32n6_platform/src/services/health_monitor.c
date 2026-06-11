#include "health_monitor.h"
#include <string.h>

void health_monitor_init(health_monitor_t *monitor)
{
    if (monitor != NULL) {
        memset(monitor, 0, sizeof(*monitor));
    }
}

driver_status_t health_monitor_register(
    health_monitor_t *monitor, const char *name, uint32_t timeout_ms, bool critical)
{
    health_task_t *task;

    if ((monitor == NULL) || (name == NULL) || (timeout_ms == 0U) ||
        (monitor->count >= HEALTH_MAX_TASKS)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    task = &monitor->tasks[monitor->count++];
    task->name = name;
    task->timeout_ms = timeout_ms;
    task->last_heartbeat_ms = 0U;
    task->critical = critical;
    task->registered = true;
    return DRIVER_OK;
}

driver_status_t health_monitor_heartbeat(
    health_monitor_t *monitor, const char *name, uint32_t timestamp_ms)
{
    size_t i;

    if ((monitor == NULL) || (name == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    for (i = 0U; i < monitor->count; ++i) {
        if (strcmp(monitor->tasks[i].name, name) == 0) {
            monitor->tasks[i].last_heartbeat_ms = timestamp_ms;
            return DRIVER_OK;
        }
    }
    return DRIVER_ERROR_NOT_READY;
}

bool health_monitor_all_critical_healthy(
    const health_monitor_t *monitor, uint32_t now_ms, const char **failed_task)
{
    size_t i;

    if (monitor == NULL) {
        return false;
    }
    for (i = 0U; i < monitor->count; ++i) {
        const health_task_t *task = &monitor->tasks[i];
        if (task->critical &&
            ((uint32_t)(now_ms - task->last_heartbeat_ms) > task->timeout_ms)) {
            if (failed_task != NULL) {
                *failed_task = task->name;
            }
            return false;
        }
    }
    if (failed_task != NULL) {
        *failed_task = NULL;
    }
    return true;
}
