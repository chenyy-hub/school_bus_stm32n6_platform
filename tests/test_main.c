#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "ai_person_detector.h"
#include "actuator_arbitrator.h"
#include "distance_filter.h"
#include "door_switch.h"
#include "fsr406.h"
#include "dtc_service.h"
#include "health_monitor.h"
#include "protocol.h"
#include "safety_state_machine.h"
#include "sensor_freshness.h"
#include "speed_estimator.h"
#include "upgrade_manager.h"

static unsigned int failures;

#define CHECK(condition) do { \
    if (!(condition)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        ++failures; \
    } \
} while (0)

static safety_inputs_t valid_parked_inputs(void)
{
    safety_inputs_t inputs;
    memset(&inputs, 0, sizeof(inputs));
    inputs.self_test_passed = true;
    inputs.vehicle_stopped = true;
    inputs.occupancy.ai.quality = SENSOR_QUALITY_VALID;
    inputs.occupancy.ai.timestamp_ms = 1000U;
    inputs.occupancy.seat_quality = SENSOR_QUALITY_VALID;
    inputs.occupancy.temperature_quality = SENSOR_QUALITY_VALID;
    return inputs;
}

static void test_distance_spike_is_rejected(void)
{
    distance_filter_t filter;
    uint16_t filtered;
    bool danger;
    uint16_t samples[] = {1000U, 980U, 40U, 1020U, 990U};
    size_t i;

    CHECK(distance_filter_init(&filter, 200U, 20U, 4000U, 3U) == DRIVER_OK);
    for (i = 0U; i < sizeof(samples) / sizeof(samples[0]); ++i) {
        CHECK(distance_filter_update(&filter, samples[i], &filtered, &danger) == DRIVER_OK);
    }
    CHECK(filtered == 990U);
    CHECK(!danger);
}

static void test_distance_requires_continuous_confirmation(void)
{
    distance_filter_t filter;
    uint16_t filtered;
    bool danger = false;
    uint8_t i;

    CHECK(distance_filter_init(&filter, 200U, 20U, 4000U, 3U) == DRIVER_OK);
    for (i = 0U; i < 5U; ++i) {
        CHECK(distance_filter_update(&filter, 100U, &filtered, &danger) == DRIVER_OK);
    }
    CHECK(danger);
}

static void test_speed_and_counter_wrap(void)
{
    speed_estimator_t estimator;
    uint32_t rpm;

    CHECK(speed_estimator_init(&estimator, 2U, 0U, UINT32_MAX - 1U, 1500U) == DRIVER_OK);
    CHECK(speed_estimator_update(&estimator, 1000U, 2U, &rpm) == DRIVER_OK);
    CHECK(rpm == 120U);
    CHECK(speed_estimator_update(&estimator, 3000U, 2U, &rpm) == DRIVER_OK);
    CHECK(rpm == 0U);
}

static void test_timestamp_wrap(void)
{
    CHECK(sensor_timestamp_is_fresh(10U, UINT32_MAX - 10U, 25U));
    CHECK(!sensor_timestamp_is_fresh(100U, UINT32_MAX - 10U, 25U));
}

static void test_confirmed_person_is_emergency_and_latched(void)
{
    safety_manager_t manager;
    safety_inputs_t inputs = valid_parked_inputs();
    actuator_command_t command;

    safety_manager_init(&manager, 1500U);
    CHECK(safety_manager_update(&manager, &inputs, 1000U, &command) == SAFETY_NORMAL);
    CHECK(safety_manager_update(&manager, &inputs, 1001U, &command) == SAFETY_PARK_CHECK);
    inputs.occupancy.ai.person_detected = true;
    inputs.occupancy.seat_occupied = true;
    CHECK(safety_manager_update(&manager, &inputs, 1100U, &command) == SAFETY_EMERGENCY);
    CHECK(command.action == ACT_EMERGENCY_ALARM);
    inputs.occupancy.ai.person_detected = false;
    inputs.occupancy.seat_occupied = false;
    CHECK(safety_manager_update(&manager, &inputs, 1200U, &command) == SAFETY_EMERGENCY);
    inputs.manual_emergency_reset = true;
    CHECK(safety_manager_update(&manager, &inputs, 1300U, &command) == SAFETY_PARK_CHECK);
}

static void test_ai_timeout_is_degraded(void)
{
    safety_manager_t manager;
    safety_inputs_t inputs = valid_parked_inputs();
    actuator_command_t command;

    safety_manager_init(&manager, 500U);
    CHECK(safety_manager_update(&manager, &inputs, 1000U, &command) == SAFETY_NORMAL);
    CHECK(safety_manager_update(&manager, &inputs, 2000U, &command) == SAFETY_DEGRADED);
}

static void test_emergency_command_wins(void)
{
    actuator_arbitrator_t arbitrator;
    actuator_command_t normal = {ACT_NORMAL, 10U, 0U, 0U};
    actuator_command_t emergency = {ACT_EMERGENCY_ALARM, 100U, 1U, 0U};
    actuator_command_t selected;

    actuator_arbitrator_reset(&arbitrator);
    CHECK(actuator_arbitrator_submit(&arbitrator, &emergency, 0U));
    CHECK(!actuator_arbitrator_submit(&arbitrator, &normal, 0U));
    CHECK(actuator_arbitrator_get(&arbitrator, 0U, &selected));
    CHECK(selected.action == ACT_EMERGENCY_ALARM);
}

static void test_door_switch_debounce(void)
{
    door_switch_t sensor;
    door_state_t state;

    CHECK(door_switch_init(&sensor, true, 20U) == DRIVER_OK);
    CHECK(door_switch_update(&sensor, true, 0U, &state) == DRIVER_OK);
    CHECK(state == DOOR_STATE_UNKNOWN);
    CHECK(door_switch_update(&sensor, false, 5U, &state) == DRIVER_OK);
    CHECK(door_switch_update(&sensor, true, 10U, &state) == DRIVER_OK);
    CHECK(door_switch_update(&sensor, true, 29U, &state) == DRIVER_OK);
    CHECK(state == DOOR_STATE_UNKNOWN);
    CHECK(door_switch_update(&sensor, true, 30U, &state) == DRIVER_OK);
    CHECK(state == DOOR_STATE_CLOSED);
}

static void test_fsr_hysteresis_and_stability(void)
{
    fsr406_t sensor;
    bool occupied;
    uint16_t noisy_samples[] = {100U, 800U, 110U, 120U, 115U};

    CHECK(fsr406_init(&sensor, 100U, 600U, 400U, 3U) == DRIVER_OK);
    CHECK(fsr406_median_u16(noisy_samples, 5U) == 115U);
    CHECK(fsr406_update(&sensor, 700U, &occupied) == DRIVER_OK);
    CHECK(!occupied);
    CHECK(fsr406_update(&sensor, 710U, &occupied) == DRIVER_OK);
    CHECK(!occupied);
    CHECK(fsr406_update(&sensor, 720U, &occupied) == DRIVER_OK);
    CHECK(occupied);
    CHECK(fsr406_update(&sensor, 500U, &occupied) == DRIVER_OK);
    CHECK(occupied);
    CHECK(fsr406_update(&sensor, 300U, &occupied) == DRIVER_OK);
    CHECK(fsr406_update(&sensor, 300U, &occupied) == DRIVER_OK);
    CHECK(fsr406_update(&sensor, 300U, &occupied) == DRIVER_OK);
    CHECK(!occupied);
}

static void test_protocol_split_noise_and_crc_recovery(void)
{
    protocol_parser_t parser;
    protocol_frame_t input = {0};
    protocol_frame_t output;
    uint8_t encoded[PROTOCOL_MAX_FRAME_SIZE];
    size_t length;
    size_t i;
    bool received = false;

    protocol_parser_init(&parser);
    input.version = PROTOCOL_VERSION;
    input.type = MSG_AI_RESULT;
    input.sequence = 42U;
    input.length = 2U;
    input.payload[0] = 1U;
    input.payload[1] = 85U;
    CHECK(protocol_encode(&input, encoded, sizeof(encoded), &length) == DRIVER_OK);
    CHECK(!protocol_parser_push(&parser, 0x13U, &output));
    for (i = 0U; i < length; ++i) {
        received = protocol_parser_push(&parser, encoded[i], &output);
    }
    CHECK(received);
    CHECK(output.sequence == 42U);
    CHECK(output.payload[1] == 85U);

    encoded[length - 1U] ^= 0x01U;
    for (i = 0U; i < length; ++i) {
        CHECK(!protocol_parser_push(&parser, encoded[i], &output));
    }
    CHECK(parser.crc_errors == 1U);
    encoded[length - 1U] ^= 0x01U;
    received = false;
    for (i = 0U; i < length; ++i) {
        received = protocol_parser_push(&parser, encoded[i], &output);
    }
    CHECK(received);
}

static void test_dtc_and_health_monitor(void)
{
    dtc_service_t dtc;
    health_monitor_t health;
    const dtc_record_t *record;
    const char *failed_task;

    dtc_service_init(&dtc);
    CHECK(dtc_service_report(&dtc, DTC_AI_TIMEOUT, 2U, 100U) == DRIVER_OK);
    CHECK(dtc_service_report(&dtc, DTC_AI_TIMEOUT, 2U, 200U) == DRIVER_OK);
    record = dtc_service_find(&dtc, DTC_AI_TIMEOUT);
    CHECK(record != NULL);
    CHECK(record->occurrence_count == 2U);
    CHECK(dtc_service_clear(&dtc, DTC_AI_TIMEOUT, 300U) == DRIVER_OK);
    CHECK(!record->active);

    health_monitor_init(&health);
    CHECK(health_monitor_register(&health, "SafetyTask", 100U, true) == DRIVER_OK);
    CHECK(health_monitor_heartbeat(&health, "SafetyTask", 50U) == DRIVER_OK);
    CHECK(health_monitor_all_critical_healthy(&health, 100U, &failed_task));
    CHECK(!health_monitor_all_critical_healthy(&health, 151U, &failed_task));
    CHECK(strcmp(failed_task, "SafetyTask") == 0);
}

static void test_upgrade_blocks_and_image_crc(void)
{
    uint8_t storage[600] = {0};
    uint8_t image[300];
    upgrade_manager_t manager;
    size_t i;

    for (i = 0U; i < sizeof(image); ++i) {
        image[i] = (uint8_t)i;
    }
    CHECK(upgrade_manager_init(&manager, storage, sizeof(storage)) == DRIVER_OK);
    CHECK(upgrade_manager_begin(&manager, sizeof(image),
                                upgrade_crc32(image, sizeof(image))) == DRIVER_OK);
    CHECK(upgrade_manager_write_block(&manager, 0U, image, 256U,
                                      upgrade_crc32(image, 256U)) == DRIVER_OK);
    CHECK(upgrade_manager_write_block(&manager, 1U, &image[256], 44U,
                                      upgrade_crc32(&image[256], 44U)) == DRIVER_OK);
    CHECK(upgrade_manager_finish(&manager) == DRIVER_OK);
    CHECK(manager.state == UPGRADE_VALID);

    CHECK(upgrade_manager_begin(&manager, sizeof(image),
                                upgrade_crc32(image, sizeof(image))) == DRIVER_OK);
    CHECK(upgrade_manager_write_block(&manager, 0U, image, 256U, 0U) == DRIVER_ERROR_CRC);
    CHECK(manager.state == UPGRADE_RECEIVING);
}

static void test_ai_person_selection(void)
{
    ai_person_detector_config_t config = {1U, 60U, 1000U};
    ai_detection_t detections[] = {
        {0U, 0U, 20U, 20U, 1U, 99U},
        {0U, 0U, 40U, 50U, 2U, 95U},
        {0U, 0U, 40U, 50U, 1U, 82U}
    };
    ai_person_result_t result;

    CHECK(ai_person_detector_select(&config, detections, 3U, 1234U, &result));
    CHECK(result.person_detected);
    CHECK(result.confidence_percent == 82U);
    CHECK(result.timestamp_ms == 1234U);
}

int main(void)
{
    test_distance_spike_is_rejected();
    test_distance_requires_continuous_confirmation();
    test_speed_and_counter_wrap();
    test_timestamp_wrap();
    test_confirmed_person_is_emergency_and_latched();
    test_ai_timeout_is_degraded();
    test_emergency_command_wins();
    test_door_switch_debounce();
    test_fsr_hysteresis_and_stability();
    test_protocol_split_noise_and_crc_recovery();
    test_dtc_and_health_monitor();
    test_upgrade_blocks_and_image_crc();
    test_ai_person_selection();
    printf("%s: %u failure(s)\n", failures == 0U ? "PASS" : "FAIL", failures);
    return failures == 0U ? 0 : 1;
}
