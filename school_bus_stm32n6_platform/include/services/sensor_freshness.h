#ifndef SCHOOL_BUS_SENSOR_FRESHNESS_H
#define SCHOOL_BUS_SENSOR_FRESHNESS_H

#include <stdbool.h>
#include <stdint.h>

bool sensor_timestamp_is_fresh(uint32_t now_ms, uint32_t timestamp_ms, uint32_t timeout_ms);

#endif
