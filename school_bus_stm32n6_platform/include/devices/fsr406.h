#ifndef SCHOOL_BUS_FSR406_H
#define SCHOOL_BUS_FSR406_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "driver_status.h"

/*
 * FSR 406 是非线性压力传感器。本驱动不估算精确重量，只判断座椅是否被占用。
 * raw_adc 应来自 ADC + DMA 多次采样后的平均值或中值。
 */

typedef struct {
    uint16_t empty_baseline;
    uint16_t occupied_threshold;
    uint16_t release_threshold;
    uint16_t stable_sample_count;
    uint16_t occupied_count;
    uint16_t released_count;
    bool occupied;
} fsr406_t;

driver_status_t fsr406_init(
    fsr406_t *sensor,
    uint16_t empty_baseline,
    uint16_t occupied_threshold,
    uint16_t release_threshold,
    uint16_t stable_sample_count);

driver_status_t fsr406_update(fsr406_t *sensor, uint16_t raw_adc, bool *occupied);
uint16_t fsr406_median_u16(uint16_t *samples, size_t count);

#endif
