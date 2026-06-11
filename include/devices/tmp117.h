#ifndef SCHOOL_BUS_TMP117_H
#define SCHOOL_BUS_TMP117_H

#include <stdbool.h>
#include <stdint.h>
#include "bus_io.h"

#define TMP117_I2C_ADDRESS_DEFAULT       0x48U
#define TMP117_TEMPERATURE_LSB_C         0.0078125f

#define TMP117_REG_TEMPERATURE           0x00U
#define TMP117_REG_CONFIGURATION         0x01U
#define TMP117_REG_HIGH_LIMIT            0x02U
#define TMP117_REG_LOW_LIMIT             0x03U
#define TMP117_REG_EEPROM_UNLOCK         0x04U
#define TMP117_REG_DEVICE_ID             0x0FU

typedef struct {
    const bus_io_t *bus;
    uint8_t address_7bit;
} tmp117_t;

driver_status_t tmp117_init(tmp117_t *device, const bus_io_t *bus, uint8_t address_7bit);
driver_status_t tmp117_read_device_id(tmp117_t *device, uint16_t *device_id);
driver_status_t tmp117_read_temperature_c(tmp117_t *device, float *temperature_c);
driver_status_t tmp117_set_alert_limits_c(tmp117_t *device, float low_c, float high_c);
driver_status_t tmp117_start_one_shot(tmp117_t *device);
driver_status_t tmp117_is_data_ready(tmp117_t *device, bool *ready);

#endif

