#include "speed_estimator.h"
#include <stddef.h>

driver_status_t speed_estimator_init(
    speed_estimator_t *estimator,
    uint16_t pulses_per_revolution,
    uint32_t now_ms,
    uint32_t pulse_count,
    uint32_t zero_timeout_ms)
{
    if ((estimator == NULL) || (pulses_per_revolution == 0U) || (zero_timeout_ms == 0U)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    estimator->pulses_per_revolution = pulses_per_revolution;
    estimator->last_pulse_count = pulse_count;
    estimator->last_update_ms = now_ms;
    estimator->zero_timeout_ms = zero_timeout_ms;
    estimator->rpm = 0U;
    return DRIVER_OK;
}

driver_status_t speed_estimator_update(
    speed_estimator_t *estimator,
    uint32_t now_ms,
    uint32_t pulse_count,
    uint32_t *rpm)
{
    uint32_t elapsed_ms;
    uint32_t pulses;
    uint64_t scaled_rpm;

    if ((estimator == NULL) || (rpm == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    elapsed_ms = (uint32_t)(now_ms - estimator->last_update_ms);
    if (elapsed_ms == 0U) {
        return DRIVER_ERROR_NOT_READY;
    }
    pulses = (uint32_t)(pulse_count - estimator->last_pulse_count);
    if ((pulses == 0U) && (elapsed_ms >= estimator->zero_timeout_ms)) {
        estimator->rpm = 0U;
    } else if (pulses > 0U) {
        scaled_rpm = (uint64_t)pulses * 60000ULL;
        estimator->rpm = (uint32_t)(scaled_rpm /
            ((uint64_t)estimator->pulses_per_revolution * elapsed_ms));
    }
    estimator->last_pulse_count = pulse_count;
    estimator->last_update_ms = now_ms;
    *rpm = estimator->rpm;
    return DRIVER_OK;
}
