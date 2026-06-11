#include "distance_filter.h"

static uint16_t median(const uint16_t *values, uint8_t count)
{
    uint16_t copy[DISTANCE_FILTER_WINDOW_SIZE];
    uint8_t i;
    uint8_t j;

    for (i = 0U; i < count; ++i) {
        copy[i] = values[i];
    }
    for (i = 1U; i < count; ++i) {
        uint16_t value = copy[i];
        j = i;
        while ((j > 0U) && (copy[j - 1U] > value)) {
            copy[j] = copy[j - 1U];
            --j;
        }
        copy[j] = value;
    }
    return copy[count / 2U];
}

driver_status_t distance_filter_init(
    distance_filter_t *filter,
    uint16_t danger_threshold_mm,
    uint16_t minimum_valid_mm,
    uint16_t maximum_valid_mm,
    uint8_t required_danger_samples)
{
    uint8_t i;

    if ((filter == NULL) || (minimum_valid_mm >= danger_threshold_mm) ||
        (danger_threshold_mm >= maximum_valid_mm) || (required_danger_samples == 0U)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    filter->danger_threshold_mm = danger_threshold_mm;
    filter->minimum_valid_mm = minimum_valid_mm;
    filter->maximum_valid_mm = maximum_valid_mm;
    filter->required_danger_samples = required_danger_samples;
    filter->danger_count = 0U;
    filter->sample_count = 0U;
    filter->next_index = 0U;
    filter->danger = false;
    for (i = 0U; i < DISTANCE_FILTER_WINDOW_SIZE; ++i) {
        filter->samples_mm[i] = 0U;
    }
    return DRIVER_OK;
}

driver_status_t distance_filter_update(
    distance_filter_t *filter,
    uint16_t distance_mm,
    uint16_t *filtered_distance_mm,
    bool *danger)
{
    uint16_t filtered;

    if ((filter == NULL) || (filtered_distance_mm == NULL) || (danger == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    if ((distance_mm < filter->minimum_valid_mm) || (distance_mm > filter->maximum_valid_mm)) {
        return DRIVER_ERROR_RANGE;
    }

    filter->samples_mm[filter->next_index] = distance_mm;
    filter->next_index = (uint8_t)((filter->next_index + 1U) % DISTANCE_FILTER_WINDOW_SIZE);
    if (filter->sample_count < DISTANCE_FILTER_WINDOW_SIZE) {
        ++filter->sample_count;
    }

    filtered = median(filter->samples_mm, filter->sample_count);
    if (filtered <= filter->danger_threshold_mm) {
        if (filter->danger_count < filter->required_danger_samples) {
            ++filter->danger_count;
        }
    } else {
        filter->danger_count = 0U;
        filter->danger = false;
    }
    if (filter->danger_count >= filter->required_danger_samples) {
        filter->danger = true;
    }

    *filtered_distance_mm = filtered;
    *danger = filter->danger;
    return DRIVER_OK;
}
