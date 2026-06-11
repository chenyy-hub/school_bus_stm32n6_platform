#ifndef SCHOOL_BUS_AI_PERSON_DETECTOR_H
#define SCHOOL_BUS_AI_PERSON_DETECTOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "occupancy_inputs.h"

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint16_t class_id;
    uint8_t confidence_percent;
} ai_detection_t;

typedef struct {
    uint16_t person_class_id;
    uint8_t minimum_confidence_percent;
    uint16_t minimum_box_area;
} ai_person_detector_config_t;

bool ai_person_detector_select(
    const ai_person_detector_config_t *config,
    const ai_detection_t *detections,
    size_t detection_count,
    uint32_t timestamp_ms,
    ai_person_result_t *result);

#endif

