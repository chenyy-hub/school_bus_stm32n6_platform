#include "actuator_arbitrator.h"
#include <stddef.h>

static bool expired(uint32_t now_ms, uint32_t expire_ms)
{
    return (expire_ms != 0U) && ((int32_t)(now_ms - expire_ms) >= 0);
}

void actuator_arbitrator_reset(actuator_arbitrator_t *arbitrator)
{
    if (arbitrator != NULL) {
        arbitrator->has_command = false;
    }
}

bool actuator_arbitrator_submit(
    actuator_arbitrator_t *arbitrator,
    const actuator_command_t *command,
    uint32_t now_ms)
{
    if ((arbitrator == NULL) || (command == NULL) || expired(now_ms, command->expire_ms)) {
        return false;
    }
    if ((!arbitrator->has_command) || expired(now_ms, arbitrator->selected.expire_ms) ||
        (command->priority > arbitrator->selected.priority) ||
        ((command->priority == arbitrator->selected.priority) &&
         (command->action > arbitrator->selected.action))) {
        arbitrator->selected = *command;
        arbitrator->has_command = true;
        return true;
    }
    return false;
}

bool actuator_arbitrator_get(
    actuator_arbitrator_t *arbitrator,
    uint32_t now_ms,
    actuator_command_t *command)
{
    if ((arbitrator == NULL) || (command == NULL) || (!arbitrator->has_command)) {
        return false;
    }
    if (expired(now_ms, arbitrator->selected.expire_ms)) {
        arbitrator->has_command = false;
        return false;
    }
    *command = arbitrator->selected;
    return true;
}
