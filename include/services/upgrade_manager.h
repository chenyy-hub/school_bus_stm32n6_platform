#ifndef SCHOOL_BUS_UPGRADE_MANAGER_H
#define SCHOOL_BUS_UPGRADE_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "driver_status.h"

#define UPGRADE_BLOCK_SIZE 256U

typedef enum {
    UPGRADE_IDLE = 0,
    UPGRADE_RECEIVING,
    UPGRADE_VALID,
    UPGRADE_FAILED
} upgrade_state_t;

typedef struct {
    uint8_t *storage;
    size_t capacity;
    uint32_t expected_length;
    uint32_t expected_crc32;
    uint32_t received_length;
    uint16_t next_block_index;
    upgrade_state_t state;
} upgrade_manager_t;

uint32_t upgrade_crc32(const uint8_t *data, size_t length);
driver_status_t upgrade_manager_init(
    upgrade_manager_t *manager, uint8_t *storage, size_t capacity);
driver_status_t upgrade_manager_begin(
    upgrade_manager_t *manager, uint32_t image_length, uint32_t image_crc32);
driver_status_t upgrade_manager_write_block(
    upgrade_manager_t *manager,
    uint16_t block_index,
    const uint8_t *data,
    size_t length,
    uint32_t block_crc32);
driver_status_t upgrade_manager_finish(upgrade_manager_t *manager);
void upgrade_manager_cancel(upgrade_manager_t *manager);

#endif
