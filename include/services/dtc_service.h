#ifndef SCHOOL_BUS_DTC_SERVICE_H
#define SCHOOL_BUS_DTC_SERVICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "driver_status.h"

#define DTC_MAX_RECORDS 16U

typedef enum {
    DTC_AI_TIMEOUT = 0x1001,
    DTC_PROTOCOL_CRC = 0x1002,
    DTC_DISTANCE_TIMEOUT = 0x1003,
    DTC_IMU_TIMEOUT = 0x1004,
    DTC_TASK_TIMEOUT = 0x1005,
    DTC_QUEUE_OVERFLOW = 0x1006,
    DTC_FIRMWARE_CRC = 0x1007,
    DTC_FLASH_VERIFY = 0x1008
} dtc_code_t;

typedef struct {
    uint16_t code;
    uint8_t severity;
    bool active;
    uint32_t first_time_ms;
    uint32_t last_time_ms;
    uint32_t occurrence_count;
} dtc_record_t;

typedef struct {
    dtc_record_t records[DTC_MAX_RECORDS];
    size_t count;
} dtc_service_t;

void dtc_service_init(dtc_service_t *service);
driver_status_t dtc_service_report(
    dtc_service_t *service, uint16_t code, uint8_t severity, uint32_t timestamp_ms);
driver_status_t dtc_service_clear(dtc_service_t *service, uint16_t code, uint32_t timestamp_ms);
const dtc_record_t *dtc_service_find(const dtc_service_t *service, uint16_t code);

#endif
