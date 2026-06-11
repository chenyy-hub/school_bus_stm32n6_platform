#ifndef SCHOOL_BUS_DISTANCE_FILTER_H
#define SCHOOL_BUS_DISTANCE_FILTER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "driver_status.h"

#define DISTANCE_FILTER_WINDOW_SIZE 5U

typedef struct {
    uint16_t danger_threshold_mm;
    uint16_t minimum_valid_mm;
    uint16_t maximum_valid_mm;
    uint8_t required_danger_samples;
    uint8_t danger_count;
    uint8_t sample_count;
    uint8_t next_index;
    uint16_t samples_mm[DISTANCE_FILTER_WINDOW_SIZE];
    bool danger;
} distance_filter_t;

driver_status_t distance_filter_init(
    distance_filter_t *filter,
    uint16_t danger_threshold_mm,
    uint16_t minimum_valid_mm,
    uint16_t maximum_valid_mm,
    uint8_t required_danger_samples);

driver_status_t distance_filter_update(
    distance_filter_t *filter,
    uint16_t distance_mm,
    uint16_t *filtered_distance_mm,
    bool *danger);

#endif
