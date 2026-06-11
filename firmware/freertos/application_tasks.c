#include "freertos_application.h"

#include <string.h>
#include "FreeRTOS.h"
#include "event_groups.h"
#include "queue.h"
#include "task.h"

#include "actuator_arbitrator.h"
#include "dtc_service.h"
#include "protocol.h"
#include "runtime_hooks.h"
#include "safety_state_machine.h"

#define SENSOR_TASK_PERIOD_MS           50U
#define SAFETY_TASK_PERIOD_MS           10U
#define HEALTH_TASK_PERIOD_MS           500U
#define AI_TASK_PERIOD_MS               200U

#define TASK_PRIO_ACTUATOR              6U
#define TASK_PRIO_SAFETY                6U
#define TASK_PRIO_COMM_RX               5U
#define TASK_PRIO_SENSOR                4U
#define TASK_PRIO_UPGRADE               4U
#define TASK_PRIO_AI                    3U
#define TASK_PRIO_HEALTH                3U

#define STACK_ACTUATOR                  512U
#define STACK_SAFETY                    768U
#define STACK_COMM_RX                   768U
#define STACK_SENSOR                    768U
#define STACK_UPGRADE                   1024U
#define STACK_AI                        1536U
#define STACK_HEALTH                    768U

#define HEARTBEAT_SENSOR_BIT            (1UL << 0U)
#define HEARTBEAT_SAFETY_BIT            (1UL << 1U)
#define HEARTBEAT_ACTUATOR_BIT          (1UL << 2U)
#define HEARTBEAT_COMM_BIT              (1UL << 3U)
#define HEARTBEAT_AI_BIT                (1UL << 4U)
#define CRITICAL_FAULT_BIT              (1UL << 8U)
#define AI_OFFLINE_BIT                  (1UL << 9U)

#define REQUIRED_CRITICAL_HEARTBEATS \
    (HEARTBEAT_SENSOR_BIT | HEARTBEAT_SAFETY_BIT | HEARTBEAT_ACTUATOR_BIT | HEARTBEAT_COMM_BIT)

static QueueHandle_t sensor_queue;
static QueueHandle_t ai_queue;
static QueueHandle_t actuator_queue;
static QueueHandle_t rx_byte_queue;
static QueueHandle_t door_edge_queue;
static QueueHandle_t vehicle_state_queue;
static QueueHandle_t upgrade_queue;
static EventGroupHandle_t system_events;

static safety_manager_t safety_manager;
static actuator_arbitrator_t actuator_arbitrator;
static dtc_service_t dtc_service;

typedef struct {
    bool engine_on;
    bool vehicle_stopped;
} vehicle_state_message_t;

static void sensor_task(void *argument);
static void ai_task(void *argument);
static void comm_rx_task(void *argument);
static void safety_task(void *argument);
static void actuator_task(void *argument);
static void health_task(void *argument);
static void upgrade_task(void *argument);

bool freertos_application_start(void)
{
    BaseType_t ok = pdPASS;

    if (!runtime_board_init()) {
        return false;
    }
    safety_manager_init(&safety_manager, 1500U);
    actuator_arbitrator_reset(&actuator_arbitrator);
    dtc_service_init(&dtc_service);

    sensor_queue = xQueueCreate(1U, sizeof(occupancy_inputs_t));
    ai_queue = xQueueCreate(1U, sizeof(ai_person_result_t));
    actuator_queue = xQueueCreate(8U, sizeof(actuator_command_t));
    rx_byte_queue = xQueueCreate(512U, sizeof(uint8_t));
    door_edge_queue = xQueueCreate(8U, sizeof(bool));
    vehicle_state_queue = xQueueCreate(1U, sizeof(vehicle_state_message_t));
    upgrade_queue = xQueueCreate(4U, sizeof(protocol_frame_t));
    system_events = xEventGroupCreate();

    if ((sensor_queue == NULL) || (ai_queue == NULL) || (actuator_queue == NULL) ||
        (rx_byte_queue == NULL) || (door_edge_queue == NULL) ||
        (vehicle_state_queue == NULL) || (upgrade_queue == NULL) ||
        (system_events == NULL)) {
        return false;
    }

    ok &= xTaskCreate(actuator_task, "ActuatorTask", STACK_ACTUATOR, NULL,
                      TASK_PRIO_ACTUATOR, NULL);
    ok &= xTaskCreate(safety_task, "SafetyTask", STACK_SAFETY, NULL,
                      TASK_PRIO_SAFETY, NULL);
    ok &= xTaskCreate(comm_rx_task, "CommRxTask", STACK_COMM_RX, NULL,
                      TASK_PRIO_COMM_RX, NULL);
    ok &= xTaskCreate(sensor_task, "SensorTask", STACK_SENSOR, NULL,
                      TASK_PRIO_SENSOR, NULL);
    ok &= xTaskCreate(upgrade_task, "UpgradeTask", STACK_UPGRADE, NULL,
                      TASK_PRIO_UPGRADE, NULL);
    ok &= xTaskCreate(ai_task, "AITask", STACK_AI, NULL, TASK_PRIO_AI, NULL);
    ok &= xTaskCreate(health_task, "HealthTask", STACK_HEALTH, NULL,
                      TASK_PRIO_HEALTH, NULL);
    return ok == pdPASS;
}

void freertos_application_set_vehicle_state(bool engine_on, bool vehicle_stopped)
{
    vehicle_state_message_t state = {engine_on, vehicle_stopped};

    if (vehicle_state_queue != NULL) {
        (void)xQueueOverwrite(vehicle_state_queue, &state);
    }
}

void freertos_application_rx_byte_from_isr(uint8_t byte)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    if (rx_byte_queue != NULL) {
        (void)xQueueSendFromISR(rx_byte_queue, &byte, &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}

void freertos_application_door_level_from_isr(bool level)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    if (door_edge_queue != NULL) {
        (void)xQueueSendFromISR(door_edge_queue, &level, &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}

static void sensor_task(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    occupancy_inputs_t inputs;
    bool door_level;

    (void)argument;
    memset(&inputs, 0, sizeof(inputs));
    for (;;) {
        while (xQueueReceive(door_edge_queue, &door_level, 0U) == pdPASS) {
            (void)door_level; /* Cube BSP 中将边沿交给 door_switch_update() 消抖。 */
        }
        if (runtime_sensor_read(&inputs)) {
            inputs.timestamp_ms = runtime_time_ms();
            (void)xQueueOverwrite(sensor_queue, &inputs);
        }
        (void)xEventGroupSetBits(system_events, HEARTBEAT_SENSOR_BIT);
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS));
    }
}

static void ai_task(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    ai_person_result_t result;

    (void)argument;
    memset(&result, 0, sizeof(result));
    for (;;) {
        if (runtime_ai_infer(&result)) {
            result.timestamp_ms = runtime_time_ms();
            result.quality = SENSOR_QUALITY_VALID;
            (void)xQueueOverwrite(ai_queue, &result);
            (void)xEventGroupClearBits(system_events, AI_OFFLINE_BIT);
        } else {
            (void)xEventGroupSetBits(system_events, AI_OFFLINE_BIT);
        }
        (void)xEventGroupSetBits(system_events, HEARTBEAT_AI_BIT);
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(AI_TASK_PERIOD_MS));
    }
}

static void dispatch_external_frame(const protocol_frame_t *frame)
{
    ai_person_result_t result;

    if ((frame->type == MSG_AI_RESULT) && (frame->length >= 2U)) {
        memset(&result, 0, sizeof(result));
        result.person_detected = frame->payload[0] != 0U;
        result.confidence_percent = frame->payload[1];
        result.timestamp_ms = runtime_time_ms();
        result.quality = SENSOR_QUALITY_VALID;
        (void)xQueueOverwrite(ai_queue, &result);
    } else if ((frame->type >= MSG_UPGRADE_BEGIN) && (frame->type <= MSG_UPGRADE_CANCEL)) {
        if (xQueueSend(upgrade_queue, frame, 0U) != pdPASS) {
            (void)xEventGroupSetBits(system_events, CRITICAL_FAULT_BIT);
        }
    }
}

static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8U);
}

static uint32_t read_u32_le(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8U) |
           ((uint32_t)data[2] << 16U) | ((uint32_t)data[3] << 24U);
}

static void upgrade_task(void *argument)
{
    protocol_frame_t frame;
    bool ok;

    (void)argument;
    for (;;) {
        if (xQueueReceive(upgrade_queue, &frame, portMAX_DELAY) != pdPASS) {
            continue;
        }
        ok = false;
        if ((frame.type == MSG_UPGRADE_BEGIN) && (frame.length == 8U)) {
            ok = runtime_upgrade_begin(read_u32_le(&frame.payload[0]),
                                       read_u32_le(&frame.payload[4]));
        } else if ((frame.type == MSG_UPGRADE_BLOCK) && (frame.length >= 7U)) {
            ok = runtime_upgrade_write_block(
                read_u16_le(&frame.payload[0]), &frame.payload[6],
                (uint16_t)(frame.length - 6U), read_u32_le(&frame.payload[2]));
        } else if (frame.type == MSG_UPGRADE_FINISH) {
            ok = runtime_upgrade_finish();
        } else if (frame.type == MSG_UPGRADE_CANCEL) {
            runtime_upgrade_cancel();
            ok = true;
        }
        if (!ok) {
            runtime_log_text("upgrade operation failed");
        }
    }
}

static void comm_rx_task(void *argument)
{
    protocol_parser_t parser;
    protocol_frame_t frame;
    uint8_t byte;

    (void)argument;
    protocol_parser_init(&parser);
    for (;;) {
        if (xQueueReceive(rx_byte_queue, &byte, pdMS_TO_TICKS(100U)) == pdPASS) {
            if (protocol_parser_push(&parser, byte, &frame)) {
                dispatch_external_frame(&frame);
            }
        }
        (void)xEventGroupSetBits(system_events, HEARTBEAT_COMM_BIT);
    }
}

static void safety_task(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    safety_inputs_t inputs;
    ai_person_result_t ai_result;
    actuator_command_t command;
    occupancy_inputs_t latest_occupancy;
    vehicle_state_message_t vehicle_state;

    (void)argument;
    memset(&inputs, 0, sizeof(inputs));
    memset(&latest_occupancy, 0, sizeof(latest_occupancy));
    inputs.self_test_passed = true;
    inputs.engine_on = true;
    vehicle_state.engine_on = true;
    vehicle_state.vehicle_stopped = false;

    for (;;) {
        if (xQueuePeek(sensor_queue, &latest_occupancy, 0U) == pdPASS) {
            inputs.occupancy = latest_occupancy;
        }
        if (xQueuePeek(ai_queue, &ai_result, 0U) == pdPASS) {
            inputs.occupancy.ai = ai_result;
        }
        if (xQueuePeek(vehicle_state_queue, &vehicle_state, 0U) == pdPASS) {
            inputs.engine_on = vehicle_state.engine_on;
            inputs.vehicle_stopped = vehicle_state.vehicle_stopped;
        }
        inputs.critical_sensor_fault =
            (xEventGroupGetBits(system_events) & CRITICAL_FAULT_BIT) != 0U;

        (void)safety_manager_update(&safety_manager, &inputs, runtime_time_ms(), &command);
        if (xQueueSend(actuator_queue, &command, 0U) != pdPASS) {
            (void)xEventGroupSetBits(system_events, CRITICAL_FAULT_BIT);
        }
        (void)xEventGroupSetBits(system_events, HEARTBEAT_SAFETY_BIT);
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SAFETY_TASK_PERIOD_MS));
    }
}

static void actuator_task(void *argument)
{
    actuator_command_t received;
    actuator_command_t selected;

    (void)argument;
    for (;;) {
        if (xQueueReceive(actuator_queue, &received, pdMS_TO_TICKS(10U)) == pdPASS) {
            (void)actuator_arbitrator_submit(&actuator_arbitrator, &received,
                                             runtime_time_ms());
        }
        if (actuator_arbitrator_get(&actuator_arbitrator, runtime_time_ms(), &selected)) {
            runtime_actuator_apply(&selected);
        }
        (void)xEventGroupSetBits(system_events, HEARTBEAT_ACTUATOR_BIT);
    }
}

static void health_task(void *argument)
{
    EventBits_t heartbeats;

    (void)argument;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(HEALTH_TASK_PERIOD_MS));
        heartbeats = xEventGroupGetBits(system_events);
        if ((heartbeats & REQUIRED_CRITICAL_HEARTBEATS) == REQUIRED_CRITICAL_HEARTBEATS) {
            (void)xEventGroupClearBits(system_events, REQUIRED_CRITICAL_HEARTBEATS);
            (void)xEventGroupClearBits(system_events, CRITICAL_FAULT_BIT);
            runtime_watchdog_feed();
        } else {
            (void)xEventGroupSetBits(system_events, CRITICAL_FAULT_BIT);
            (void)dtc_service_report(&dtc_service, DTC_TASK_TIMEOUT, 3U, runtime_time_ms());
            runtime_log_text("critical task heartbeat timeout");
        }
        if ((heartbeats & HEARTBEAT_AI_BIT) == 0U) {
            (void)xEventGroupSetBits(system_events, AI_OFFLINE_BIT);
            (void)dtc_service_report(&dtc_service, DTC_AI_TIMEOUT, 2U, runtime_time_ms());
        } else {
            (void)xEventGroupClearBits(system_events, HEARTBEAT_AI_BIT);
        }
    }
}
