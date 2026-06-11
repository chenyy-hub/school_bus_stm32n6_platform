#ifndef SCHOOL_BUS_BMI088_ADAPTER_H
#define SCHOOL_BUS_BMI088_ADAPTER_H

#include <stdint.h>
#include "bus_io.h"

#define BMI088_ACCEL_I2C_ADDRESS_LOW     0x18U
#define BMI088_ACCEL_I2C_ADDRESS_HIGH    0x19U
#define BMI088_GYRO_I2C_ADDRESS_LOW      0x68U
#define BMI088_GYRO_I2C_ADDRESS_HIGH     0x69U

/*
 * 本文件包装 Bosch BMI08x SensorAPI。
 * 适配层负责设备 ID、原始数据读取、偏置校准和静态倾角计算。
 */

typedef struct {
    float accel_mps2[3];
    float gyro_rads[3];
    float temperature_c;
    uint32_t timestamp_ms;
} bmi088_sample_t;

typedef struct {
    const bus_io_t *bus;
    uint32_t accel_chip_select;
    uint32_t gyro_chip_select;
    void *vendor_driver_context;
} bmi088_t;

driver_status_t bmi088_adapter_init(
    bmi088_t *device,
    const bus_io_t *bus,
    uint32_t accel_chip_select,
    uint32_t gyro_chip_select);

driver_status_t bmi088_adapter_read(bmi088_t *device, bmi088_sample_t *sample);
driver_status_t bmi088_adapter_calibrate_stationary(bmi088_t *device, uint16_t sample_count);
driver_status_t bmi088_compute_static_tilt_deg(
    const bmi088_sample_t *sample,
    float *pitch_deg,
    float *roll_deg);

#endif
