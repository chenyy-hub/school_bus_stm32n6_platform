#ifndef SCHOOL_BUS_VL53L1X_ADAPTER_H
#define SCHOOL_BUS_VL53L1X_ADAPTER_H

#include <stdbool.h>
#include <stdint.h>
#include "bus_io.h"

#define VL53L1X_I2C_ADDRESS_DEFAULT      0x29U

/*
 * 本文件是项目适配层，不重写 ST 官方 Ultra Lite Driver。
 * 实现文件应调用 STSW-IMG009/VL53L1X ULD，并将结果转换为本项目的数据结构。
 */

typedef enum {
    VL53L1X_DISTANCE_VALID = 0,
    VL53L1X_DISTANCE_OUT_OF_RANGE,
    VL53L1X_DISTANCE_SIGNAL_LOW,
    VL53L1X_DISTANCE_HARDWARE_ERROR
} vl53l1x_distance_status_t;

typedef struct {
    uint16_t distance_mm;
    uint16_t signal_rate;
    uint32_t timestamp_ms;
    vl53l1x_distance_status_t status;
} vl53l1x_sample_t;

typedef struct {
    const bus_io_t *bus;
    uint8_t address_7bit;
    void *vendor_driver_context;
} vl53l1x_t;

driver_status_t vl53l1x_adapter_init(vl53l1x_t *device, const bus_io_t *bus);
driver_status_t vl53l1x_adapter_start(vl53l1x_t *device, uint16_t period_ms);
driver_status_t vl53l1x_adapter_stop(vl53l1x_t *device);
driver_status_t vl53l1x_adapter_data_ready(vl53l1x_t *device, bool *ready);
driver_status_t vl53l1x_adapter_read(vl53l1x_t *device, vl53l1x_sample_t *sample);

#endif

