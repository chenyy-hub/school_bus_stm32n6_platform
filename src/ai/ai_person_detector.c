#include "ai_person_detector.h"

#include <string.h>

bool ai_person_detector_select(
    const ai_person_detector_config_t *config,
    const ai_detection_t *detections,
    size_t detection_count,
    uint32_t timestamp_ms,
    ai_person_result_t *result)
{
    size_t i;
    uint8_t best_confidence = 0U;

    if ((config == NULL) || (result == NULL) ||
        ((detections == NULL) && (detection_count != 0U))) {
        return false;
    }

    memset(result, 0, sizeof(*result));
    result->timestamp_ms = timestamp_ms;
    result->quality = SENSOR_QUALITY_VALID;

    for (i = 0U; i < detection_count; ++i) {
        uint32_t area = (uint32_t)detections[i].width * detections[i].height;
        if ((detections[i].class_id == config->person_class_id) &&
            (detections[i].confidence_percent >= config->minimum_confidence_percent) &&
            (area >= config->minimum_box_area) &&
            (detections[i].confidence_percent > best_confidence)) {
            best_confidence = detections[i].confidence_percent;
        }
    }

    result->person_detected = best_confidence != 0U;
    result->confidence_percent = best_confidence;
    return true;
}

