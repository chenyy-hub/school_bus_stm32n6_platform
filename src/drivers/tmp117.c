#include "tmp117.h"

static driver_status_t read_u16(tmp117_t *device, uint8_t reg, uint16_t *value)
{
    uint8_t data[2];
    driver_status_t status;

    if ((device == NULL) || (value == NULL) || (device->bus == NULL) ||
        (device->bus->i2c_read == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    status = device->bus->i2c_read(device->bus->context, device->address_7bit, reg, 1U,
                                   data, sizeof(data), 20U);
    if (status == DRIVER_OK) {
        *value = ((uint16_t)data[0] << 8U) | data[1];
    }
    return status;
}

static driver_status_t write_u16(tmp117_t *device, uint8_t reg, uint16_t value)
{
    uint8_t data[2] = {(uint8_t)(value >> 8U), (uint8_t)value};

    if ((device == NULL) || (device->bus == NULL) || (device->bus->i2c_write == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    return device->bus->i2c_write(device->bus->context, device->address_7bit, reg, 1U,
                                  data, sizeof(data), 20U);
}

driver_status_t tmp117_init(tmp117_t *device, const bus_io_t *bus, uint8_t address_7bit)
{
    if ((device == NULL) || (bus == NULL) || (bus->i2c_read == NULL) ||
        (bus->i2c_write == NULL) || (address_7bit > 0x7FU)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    device->bus = bus;
    device->address_7bit = address_7bit;
    return DRIVER_OK;
}

driver_status_t tmp117_read_device_id(tmp117_t *device, uint16_t *device_id)
{
    return read_u16(device, TMP117_REG_DEVICE_ID, device_id);
}

driver_status_t tmp117_read_temperature_c(tmp117_t *device, float *temperature_c)
{
    uint16_t raw;
    driver_status_t status;

    if (temperature_c == NULL) {
        return DRIVER_ERROR_ARGUMENT;
    }
    status = read_u16(device, TMP117_REG_TEMPERATURE, &raw);
    if (status == DRIVER_OK) {
        *temperature_c = (float)(int16_t)raw * TMP117_TEMPERATURE_LSB_C;
    }
    return status;
}

driver_status_t tmp117_set_alert_limits_c(tmp117_t *device, float low_c, float high_c)
{
    driver_status_t status;
    if (low_c > high_c) {
        return DRIVER_ERROR_RANGE;
    }
    status = write_u16(device, TMP117_REG_LOW_LIMIT,
                       (uint16_t)(int16_t)(low_c / TMP117_TEMPERATURE_LSB_C));
    if (status != DRIVER_OK) {
        return status;
    }
    return write_u16(device, TMP117_REG_HIGH_LIMIT,
                     (uint16_t)(int16_t)(high_c / TMP117_TEMPERATURE_LSB_C));
}

driver_status_t tmp117_start_one_shot(tmp117_t *device)
{
    uint16_t config;
    driver_status_t status = read_u16(device, TMP117_REG_CONFIGURATION, &config);
    if (status != DRIVER_OK) {
        return status;
    }
    return write_u16(device, TMP117_REG_CONFIGURATION, (uint16_t)(config | 0x0C00U));
}

driver_status_t tmp117_is_data_ready(tmp117_t *device, bool *ready)
{
    uint16_t config;
    driver_status_t status;
    if (ready == NULL) {
        return DRIVER_ERROR_ARGUMENT;
    }
    status = read_u16(device, TMP117_REG_CONFIGURATION, &config);
    if (status == DRIVER_OK) {
        *ready = (config & 0x2000U) != 0U;
    }
    return status;
}

