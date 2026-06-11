#include "sensor_freshness.h"

bool sensor_timestamp_is_fresh(uint32_t now_ms, uint32_t timestamp_ms, uint32_t timeout_ms)
{
    return (uint32_t)(now_ms - timestamp_ms) <= timeout_ms;
}
