#include "fsr406.h"
#include <stddef.h>

driver_status_t fsr406_init(
    fsr406_t *sensor,
    uint16_t empty_baseline,
    uint16_t occupied_threshold,
    uint16_t release_threshold,
    uint16_t stable_sample_count)
{
    if ((sensor == NULL) || (release_threshold >= occupied_threshold) ||
        (empty_baseline >= occupied_threshold) || (stable_sample_count == 0U)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    sensor->empty_baseline = empty_baseline;
    sensor->occupied_threshold = occupied_threshold;
    sensor->release_threshold = release_threshold;
    sensor->stable_sample_count = stable_sample_count;
    sensor->occupied_count = 0U;
    sensor->released_count = 0U;
    sensor->occupied = false;
    return DRIVER_OK;
}

driver_status_t fsr406_update(fsr406_t *sensor, uint16_t raw_adc, bool *occupied)
{
    if ((sensor == NULL) || (occupied == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    if (!sensor->occupied) {
        sensor->released_count = 0U;
        if (raw_adc >= sensor->occupied_threshold) {
            if (sensor->occupied_count < sensor->stable_sample_count) {
                ++sensor->occupied_count;
            }
            if (sensor->occupied_count >= sensor->stable_sample_count) {
                sensor->occupied = true;
                sensor->occupied_count = 0U;
            }
        } else {
            sensor->occupied_count = 0U;
        }
    } else {
        sensor->occupied_count = 0U;
        if (raw_adc <= sensor->release_threshold) {
            if (sensor->released_count < sensor->stable_sample_count) {
                ++sensor->released_count;
            }
            if (sensor->released_count >= sensor->stable_sample_count) {
                sensor->occupied = false;
                sensor->released_count = 0U;
            }
        } else {
            sensor->released_count = 0U;
        }
    }
    *occupied = sensor->occupied;
    return DRIVER_OK;
}

uint16_t fsr406_median_u16(uint16_t *samples, size_t count)
{
    size_t i;

    if ((samples == NULL) || (count == 0U)) {
        return 0U;
    }
    for (i = 1U; i < count; ++i) {
        uint16_t value = samples[i];
        size_t j = i;
        while ((j > 0U) && (samples[j - 1U] > value)) {
            samples[j] = samples[j - 1U];
            --j;
        }
        samples[j] = value;
    }
    return samples[count / 2U];
}
