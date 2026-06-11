#ifndef SCHOOL_BUS_DOOR_SWITCH_H
#define SCHOOL_BUS_DOOR_SWITCH_H

#include <stdbool.h>
#include <stdint.h>
#include "driver_status.h"

typedef enum {
    DOOR_STATE_UNKNOWN = 0,
    DOOR_STATE_OPEN,
    DOOR_STATE_CLOSED
} door_state_t;

typedef struct {
    bool active_level;
    uint16_t debounce_ms;
    uint32_t candidate_since_ms;
    bool candidate_level;
    door_state_t state;
} door_switch_t;

driver_status_t door_switch_init(
    door_switch_t *sensor,
    bool active_level,
    uint16_t debounce_ms);

driver_status_t door_switch_update(
    door_switch_t *sensor,
    bool gpio_level,
    uint32_t timestamp_ms,
    door_state_t *state);

#endif

