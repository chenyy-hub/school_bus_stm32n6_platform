#include "dtc_service.h"
#include <string.h>

void dtc_service_init(dtc_service_t *service)
{
    if (service != NULL) {
        memset(service, 0, sizeof(*service));
    }
}

driver_status_t dtc_service_report(
    dtc_service_t *service, uint16_t code, uint8_t severity, uint32_t timestamp_ms)
{
    size_t i;
    dtc_record_t *record;

    if (service == NULL) {
        return DRIVER_ERROR_ARGUMENT;
    }
    for (i = 0U; i < service->count; ++i) {
        if (service->records[i].code == code) {
            record = &service->records[i];
            record->active = true;
            record->last_time_ms = timestamp_ms;
            ++record->occurrence_count;
            return DRIVER_OK;
        }
    }
    if (service->count >= DTC_MAX_RECORDS) {
        return DRIVER_ERROR_RANGE;
    }
    record = &service->records[service->count++];
    record->code = code;
    record->severity = severity;
    record->active = true;
    record->first_time_ms = timestamp_ms;
    record->last_time_ms = timestamp_ms;
    record->occurrence_count = 1U;
    return DRIVER_OK;
}

driver_status_t dtc_service_clear(dtc_service_t *service, uint16_t code, uint32_t timestamp_ms)
{
    size_t i;

    if (service == NULL) {
        return DRIVER_ERROR_ARGUMENT;
    }
    for (i = 0U; i < service->count; ++i) {
        if (service->records[i].code == code) {
            service->records[i].active = false;
            service->records[i].last_time_ms = timestamp_ms;
            return DRIVER_OK;
        }
    }
    return DRIVER_ERROR_NOT_READY;
}

const dtc_record_t *dtc_service_find(const dtc_service_t *service, uint16_t code)
{
    size_t i;

    if (service == NULL) {
        return NULL;
    }
    for (i = 0U; i < service->count; ++i) {
        if (service->records[i].code == code) {
            return &service->records[i];
        }
    }
    return NULL;
}
