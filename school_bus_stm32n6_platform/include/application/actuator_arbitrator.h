#ifndef SCHOOL_BUS_ACTUATOR_ARBITRATOR_H
#define SCHOOL_BUS_ACTUATOR_ARBITRATOR_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    ACT_NORMAL = 0,
    ACT_LOCAL_WARNING,
    ACT_LIMIT_SPEED,
    ACT_STOP,
    ACT_EMERGENCY_ALARM
} action_type_t;

typedef struct {
    action_type_t action;
    uint8_t priority;
    uint16_t reason_code;
    uint32_t expire_ms;
} actuator_command_t;

typedef struct {
    actuator_command_t selected;
    bool has_command;
} actuator_arbitrator_t;

void actuator_arbitrator_reset(actuator_arbitrator_t *arbitrator);
bool actuator_arbitrator_submit(
    actuator_arbitrator_t *arbitrator,
    const actuator_command_t *command,
    uint32_t now_ms);
bool actuator_arbitrator_get(
    actuator_arbitrator_t *arbitrator,
    uint32_t now_ms,
    actuator_command_t *command);

#endif
