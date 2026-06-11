#include "upgrade_manager.h"
#include <string.h>

uint32_t upgrade_crc32(const uint8_t *data, size_t length)
{
    uint32_t crc = 0xFFFFFFFFUL;
    size_t i;
    uint8_t bit;

    if (data == NULL) {
        return 0U;
    }
    for (i = 0U; i < length; ++i) {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; ++bit) {
            crc = (crc & 1U) ? ((crc >> 1U) ^ 0xEDB88320UL) : (crc >> 1U);
        }
    }
    return crc ^ 0xFFFFFFFFUL;
}

driver_status_t upgrade_manager_init(
    upgrade_manager_t *manager, uint8_t *storage, size_t capacity)
{
    if ((manager == NULL) || (storage == NULL) || (capacity == 0U)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    manager->storage = storage;
    manager->capacity = capacity;
    manager->expected_length = 0U;
    manager->expected_crc32 = 0U;
    manager->received_length = 0U;
    manager->next_block_index = 0U;
    manager->state = UPGRADE_IDLE;
    return DRIVER_OK;
}

driver_status_t upgrade_manager_begin(
    upgrade_manager_t *manager, uint32_t image_length, uint32_t image_crc32)
{
    if ((manager == NULL) || (image_length == 0U) || (image_length > manager->capacity)) {
        return DRIVER_ERROR_RANGE;
    }
    manager->expected_length = image_length;
    manager->expected_crc32 = image_crc32;
    manager->received_length = 0U;
    manager->next_block_index = 0U;
    manager->state = UPGRADE_RECEIVING;
    return DRIVER_OK;
}

driver_status_t upgrade_manager_write_block(
    upgrade_manager_t *manager,
    uint16_t block_index,
    const uint8_t *data,
    size_t length,
    uint32_t block_crc32)
{
    if ((manager == NULL) || (data == NULL) || (manager->state != UPGRADE_RECEIVING) ||
        (length == 0U) || (length > UPGRADE_BLOCK_SIZE)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    if ((block_index != manager->next_block_index) ||
        ((manager->received_length + length) > manager->expected_length)) {
        return DRIVER_ERROR_RANGE;
    }
    if (upgrade_crc32(data, length) != block_crc32) {
        return DRIVER_ERROR_CRC;
    }
    memcpy(&manager->storage[manager->received_length], data, length);
    if (memcmp(&manager->storage[manager->received_length], data, length) != 0) {
        manager->state = UPGRADE_FAILED;
        return DRIVER_ERROR_IO;
    }
    manager->received_length += (uint32_t)length;
    ++manager->next_block_index;
    return DRIVER_OK;
}

driver_status_t upgrade_manager_finish(upgrade_manager_t *manager)
{
    if ((manager == NULL) || (manager->state != UPGRADE_RECEIVING) ||
        (manager->received_length != manager->expected_length)) {
        return DRIVER_ERROR_NOT_READY;
    }
    if (upgrade_crc32(manager->storage, manager->received_length) != manager->expected_crc32) {
        manager->state = UPGRADE_FAILED;
        return DRIVER_ERROR_CRC;
    }
    manager->state = UPGRADE_VALID;
    return DRIVER_OK;
}

void upgrade_manager_cancel(upgrade_manager_t *manager)
{
    if (manager != NULL) {
        manager->state = UPGRADE_IDLE;
        manager->received_length = 0U;
        manager->next_block_index = 0U;
    }
}
