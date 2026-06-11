#include "can_transceiver.h"
#include <stddef.h>

driver_status_t can_transceiver_enable(can_transceiver_t *device)
{
    if ((device == NULL) || (device->set_standby == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    return device->set_standby(device->context, false);
}

driver_status_t can_transceiver_enter_standby(can_transceiver_t *device)
{
    if ((device == NULL) || (device->set_standby == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    return device->set_standby(device->context, true);
}
