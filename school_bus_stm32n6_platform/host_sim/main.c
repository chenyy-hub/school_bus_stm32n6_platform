#include <stdio.h>
#include "safety_state_machine.h"

static void run_step(
    safety_manager_t *manager,
    safety_inputs_t *inputs,
    uint32_t timestamp_ms,
    const char *event)
{
    actuator_command_t command;
    safety_state_t state = safety_manager_update(manager, inputs, timestamp_ms, &command);

    printf("%5u ms | %-24s | state=%-10s action=%u reason=0x%04X\n",
           timestamp_ms, event, safety_state_name(state),
           (unsigned int)command.action, command.reason_code);
}

int main(void)
{
    safety_manager_t manager;
    safety_inputs_t inputs = {0};

    safety_manager_init(&manager, 1500U);
    inputs.self_test_passed = true;
    inputs.engine_on = true;
    inputs.occupancy.ai.quality = SENSOR_QUALITY_VALID;
    inputs.occupancy.ai.timestamp_ms = 0U;
    inputs.occupancy.seat_quality = SENSOR_QUALITY_VALID;

    run_step(&manager, &inputs, 0U, "self test passed");
    inputs.engine_on = false;
    inputs.vehicle_stopped = true;
    inputs.occupancy.ai.timestamp_ms = 1000U;
    run_step(&manager, &inputs, 1000U, "parked, cabin empty");
    inputs.occupancy.ai.person_detected = true;
    inputs.occupancy.ai.confidence_percent = 82U;
    inputs.occupancy.ai.timestamp_ms = 2000U;
    run_step(&manager, &inputs, 2000U, "AI detects one person");
    inputs.occupancy.seat_occupied = true;
    run_step(&manager, &inputs, 2100U, "seat confirms occupancy");
    inputs.occupancy.ai.person_detected = false;
    inputs.occupancy.seat_occupied = false;
    inputs.manual_emergency_reset = true;
    inputs.occupancy.ai.timestamp_ms = 3000U;
    run_step(&manager, &inputs, 3000U, "manual reset after clear");
    return 0;
}
