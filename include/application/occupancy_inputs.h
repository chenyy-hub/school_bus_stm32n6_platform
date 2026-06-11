#ifndef SCHOOL_BUS_OCCUPANCY_INPUTS_H
#define SCHOOL_BUS_OCCUPANCY_INPUTS_H

#include <stdbool.h>
#include <stdint.h>
#include "door_switch.h"

typedef enum {
    SENSOR_QUALITY_INVALID = 0,
    SENSOR_QUALITY_DEGRADED,
    SENSOR_QUALITY_VALID
} sensor_quality_t;

typedef struct {
    bool person_detected;
    uint8_t confidence_percent;
    uint32_t timestamp_ms;
    sensor_quality_t quality;
} ai_person_result_t;

typedef struct {
    bool seat_occupied;
    door_state_t door_state;
    float cabin_temperature_c;
    ai_person_result_t ai;
    uint32_t timestamp_ms;
    sensor_quality_t seat_quality;
    sensor_quality_t door_quality;
    sensor_quality_t temperature_quality;
} occupancy_inputs_t;

#endif

