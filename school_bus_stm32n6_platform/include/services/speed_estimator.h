#ifndef SCHOOL_BUS_SPEED_ESTIMATOR_H
#define SCHOOL_BUS_SPEED_ESTIMATOR_H

#include <stdint.h>
#include "driver_status.h"

typedef struct {
    uint16_t pulses_per_revolution;
    uint32_t last_pulse_count;
    uint32_t last_update_ms;
    uint32_t zero_timeout_ms;
    uint32_t rpm;
} speed_estimator_t;

driver_status_t speed_estimator_init(
    speed_estimator_t *estimator,
    uint16_t pulses_per_revolution,
    uint32_t now_ms,
    uint32_t pulse_count,
    uint32_t zero_timeout_ms);

driver_status_t speed_estimator_update(
    speed_estimator_t *estimator,
    uint32_t now_ms,
    uint32_t pulse_count,
    uint32_t *rpm);

#endif
