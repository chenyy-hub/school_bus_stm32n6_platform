#include "safety_state_machine.h"
#include "sensor_freshness.h"
#include <stddef.h>

#define REASON_NONE                 0x0000U
#define REASON_PERSON_CONFIRMED     0x0101U
#define REASON_PERSON_SUSPECTED     0x0102U
#define REASON_AI_OFFLINE           0x0201U
#define REASON_SENSOR_FAULT         0x0202U
#define REASON_HIGH_TEMP_OCCUPIED   0x0301U

static void set_command(actuator_command_t *command, safety_state_t state, uint16_t reason)
{
    command->expire_ms = 0U;
    command->reason_code = reason;
    if (state == SAFETY_EMERGENCY) {
        command->action = ACT_EMERGENCY_ALARM;
        command->priority = 100U;
    } else if ((state == SAFETY_WARNING) || (state == SAFETY_DEGRADED)) {
        command->action = ACT_LOCAL_WARNING;
        command->priority = (state == SAFETY_DEGRADED) ? 70U : 60U;
    } else {
        command->action = ACT_NORMAL;
        command->priority = 10U;
    }
}

void safety_manager_init(safety_manager_t *manager, uint32_t ai_freshness_timeout_ms)
{
    if (manager != NULL) {
        manager->ai_freshness_timeout_ms = ai_freshness_timeout_ms;
        manager->state_entered_ms = 0U;
        manager->state = SAFETY_INIT;
    }
}

safety_state_t safety_manager_update(
    safety_manager_t *manager,
    const safety_inputs_t *inputs,
    uint32_t now_ms,
    actuator_command_t *command)
{
    safety_state_t next;
    uint16_t reason = REASON_NONE;
    bool parked;
    bool ai_fresh;
    bool ai_person;
    bool seat_person;
    bool confirmed_person;
    bool suspected_person;

    if ((manager == NULL) || (inputs == NULL) || (command == NULL)) {
        return SAFETY_INIT;
    }

    parked = inputs->vehicle_stopped && !inputs->engine_on;
    ai_fresh = (inputs->occupancy.ai.quality == SENSOR_QUALITY_VALID) &&
        sensor_timestamp_is_fresh(now_ms, inputs->occupancy.ai.timestamp_ms,
                                  manager->ai_freshness_timeout_ms);
    ai_person = ai_fresh && inputs->occupancy.ai.person_detected;
    seat_person = (inputs->occupancy.seat_quality == SENSOR_QUALITY_VALID) &&
        inputs->occupancy.seat_occupied;
    confirmed_person = ai_person && seat_person;
    suspected_person = ai_person || seat_person;
    next = manager->state;

    if (manager->state == SAFETY_INIT) {
        next = inputs->self_test_passed ? SAFETY_NORMAL : SAFETY_DEGRADED;
        reason = inputs->self_test_passed ? REASON_NONE : REASON_SENSOR_FAULT;
    } else if (manager->state == SAFETY_EMERGENCY) {
        if (inputs->manual_emergency_reset && !confirmed_person &&
            !(seat_person && (inputs->occupancy.cabin_temperature_c >= 45.0f))) {
            next = parked ? SAFETY_PARK_CHECK : SAFETY_NORMAL;
        } else {
            reason = REASON_PERSON_CONFIRMED;
        }
    } else if (inputs->update_requested && parked && !suspected_person) {
        next = SAFETY_UPDATE;
    } else if (!parked) {
        next = SAFETY_NORMAL;
    } else if (confirmed_person ||
               (seat_person && (inputs->occupancy.cabin_temperature_c >= 45.0f))) {
        next = SAFETY_EMERGENCY;
        reason = confirmed_person ? REASON_PERSON_CONFIRMED : REASON_HIGH_TEMP_OCCUPIED;
    } else if (inputs->critical_sensor_fault || !ai_fresh) {
        next = SAFETY_DEGRADED;
        reason = inputs->critical_sensor_fault ? REASON_SENSOR_FAULT : REASON_AI_OFFLINE;
    } else if (suspected_person) {
        next = SAFETY_WARNING;
        reason = REASON_PERSON_SUSPECTED;
    } else {
        next = SAFETY_PARK_CHECK;
    }

    if (next != manager->state) {
        manager->state = next;
        manager->state_entered_ms = now_ms;
    }
    set_command(command, manager->state, reason);
    return manager->state;
}

const char *safety_state_name(safety_state_t state)
{
    static const char *const names[] = {
        "INIT", "NORMAL", "PARK_CHECK", "WARNING", "DEGRADED", "EMERGENCY", "UPDATE"
    };
    return ((unsigned int)state < (sizeof(names) / sizeof(names[0]))) ? names[state] : "UNKNOWN";
}
