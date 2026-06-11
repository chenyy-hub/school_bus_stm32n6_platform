#include "door_switch.h"
#include <stddef.h>

driver_status_t door_switch_init(
    door_switch_t *sensor,
    bool active_level,
    uint16_t debounce_ms)
{
    if ((sensor == NULL) || (debounce_ms == 0U)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    sensor->active_level = active_level;
    sensor->debounce_ms = debounce_ms;
    sensor->candidate_since_ms = 0U;
    sensor->candidate_level = !active_level;
    sensor->state = DOOR_STATE_UNKNOWN;
    return DRIVER_OK;
}

driver_status_t door_switch_update(
    door_switch_t *sensor,
    bool gpio_level,
    uint32_t timestamp_ms,
    door_state_t *state)
{
    if ((sensor == NULL) || (state == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    if (gpio_level != sensor->candidate_level) {
        sensor->candidate_level = gpio_level;
        sensor->candidate_since_ms = timestamp_ms;
    } else if ((uint32_t)(timestamp_ms - sensor->candidate_since_ms) >= sensor->debounce_ms) {
        sensor->state = (gpio_level == sensor->active_level) ?
            DOOR_STATE_CLOSED : DOOR_STATE_OPEN;
    }
    *state = sensor->state;
    return DRIVER_OK;
}
