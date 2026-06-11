#ifndef SCHOOL_BUS_W25Q128JV_H
#define SCHOOL_BUS_W25Q128JV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "bus_io.h"

#define W25Q128JV_CAPACITY_BYTES        (16UL * 1024UL * 1024UL)
#define W25Q128JV_PAGE_SIZE_BYTES       256U
#define W25Q128JV_SECTOR_SIZE_BYTES     4096U
#define W25Q128JV_EXPECTED_JEDEC_ID     0xEF4018UL

typedef enum {
    W25Q128_REGION_FIRMWARE_BACKUP = 0,
    W25Q128_REGION_EVENT_LOG,
    W25Q128_REGION_DTC_SNAPSHOT
} w25q128_region_t;

typedef struct {
    const bus_io_t *bus;
    uint32_t chip_select;
} w25q128jv_t;

driver_status_t w25q128jv_init(
    w25q128jv_t *device,
    const bus_io_t *bus,
    uint32_t chip_select);

driver_status_t w25q128jv_read_jedec_id(w25q128jv_t *device, uint32_t *jedec_id);
driver_status_t w25q128jv_read(
    w25q128jv_t *device, uint32_t address, uint8_t *data, size_t length);
driver_status_t w25q128jv_program_page(
    w25q128jv_t *device, uint32_t address, const uint8_t *data, size_t length);
driver_status_t w25q128jv_erase_sector(w25q128jv_t *device, uint32_t address);
driver_status_t w25q128jv_wait_ready(w25q128jv_t *device, uint32_t timeout_ms);

#endif

