#ifndef SCHOOL_BUS_SENSOR_SNAPSHOT_H
#define SCHOOL_BUS_SENSOR_SNAPSHOT_H

#include <stdint.h>
#include "bmi088_adapter.h"
#include "occupancy_inputs.h"
#include "vl53l1x_adapter.h"

typedef struct {
    occupancy_inputs_t occupancy;
    bmi088_sample_t imu;
    vl53l1x_sample_t distance;
    uint32_t sequence;
    uint32_t timestamp_ms;
} sensor_snapshot_t;

#endif

