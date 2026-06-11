#ifndef SCHOOL_BUS_SAFETY_STATE_MACHINE_H
#define SCHOOL_BUS_SAFETY_STATE_MACHINE_H

#include <stdbool.h>
#include <stdint.h>
#include "actuator_arbitrator.h"
#include "occupancy_inputs.h"

typedef enum {
    SAFETY_INIT = 0,
    SAFETY_NORMAL,
    SAFETY_PARK_CHECK,
    SAFETY_WARNING,
    SAFETY_DEGRADED,
    SAFETY_EMERGENCY,
    SAFETY_UPDATE
} safety_state_t;

typedef struct {
    bool self_test_passed;
    bool engine_on;
    bool vehicle_stopped;
    bool update_requested;
    bool manual_emergency_reset;
    bool critical_sensor_fault;
    occupancy_inputs_t occupancy;
} safety_inputs_t;

typedef struct {
    uint32_t ai_freshness_timeout_ms;
    uint32_t state_entered_ms;
    safety_state_t state;
} safety_manager_t;

void safety_manager_init(safety_manager_t *manager, uint32_t ai_freshness_timeout_ms);
safety_state_t safety_manager_update(
    safety_manager_t *manager,
    const safety_inputs_t *inputs,
    uint32_t now_ms,
    actuator_command_t *command);
const char *safety_state_name(safety_state_t state);

#endif
