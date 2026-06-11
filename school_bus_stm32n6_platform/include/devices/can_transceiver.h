#ifndef SCHOOL_BUS_CAN_TRANSCEIVER_H
#define SCHOOL_BUS_CAN_TRANSCEIVER_H

#include <stdbool.h>
#include "driver_status.h"

/*
 * TCAN1042-Q1 是物理层收发器，不负责 CAN 帧解析。
 * CAN 帧收发由 STM32 FDCAN HAL 完成；此接口只控制收发器工作/待机状态。
 */

typedef driver_status_t (*can_transceiver_set_standby_fn)(void *context, bool standby);

typedef struct {
    void *context;
    can_transceiver_set_standby_fn set_standby;
} can_transceiver_t;

driver_status_t can_transceiver_enable(can_transceiver_t *device);
driver_status_t can_transceiver_enter_standby(can_transceiver_t *device);

#endif

