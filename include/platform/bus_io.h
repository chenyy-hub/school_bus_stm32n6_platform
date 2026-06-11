#ifndef SCHOOL_BUS_BUS_IO_H
#define SCHOOL_BUS_BUS_IO_H

#include <stddef.h>
#include <stdint.h>
#include "driver_status.h"

typedef driver_status_t (*bus_i2c_read_fn)(
    void *context,
    uint8_t address_7bit,
    uint16_t register_address,
    uint8_t register_address_size,
    uint8_t *data,
    size_t length,
    uint32_t timeout_ms);

typedef driver_status_t (*bus_i2c_write_fn)(
    void *context,
    uint8_t address_7bit,
    uint16_t register_address,
    uint8_t register_address_size,
    const uint8_t *data,
    size_t length,
    uint32_t timeout_ms);

typedef driver_status_t (*bus_spi_transfer_fn)(
    void *context,
    uint32_t chip_select,
    const uint8_t *tx,
    uint8_t *rx,
    size_t length,
    uint32_t timeout_ms);

typedef void (*bus_delay_ms_fn)(void *context, uint32_t delay_ms);
typedef uint32_t (*bus_time_ms_fn)(void *context);

typedef struct {
    void *context;
    bus_i2c_read_fn i2c_read;
    bus_i2c_write_fn i2c_write;
    bus_spi_transfer_fn spi_transfer;
    bus_delay_ms_fn delay_ms;
    bus_time_ms_fn time_ms;
} bus_io_t;

#endif

