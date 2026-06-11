#ifndef SCHOOL_BUS_BOARD_DEVICES_H
#define SCHOOL_BUS_BOARD_DEVICES_H

#include <stdint.h>
#include "bus_io.h"

/*
 * 这里不直接包含 STM32 HAL 头文件，使器件驱动接口可以在电脑端测试。
 * STM32 HAL 句柄和 GPIO 引脚在 board_devices.c 中完成绑定。
 */

typedef struct {
    bus_io_t sensor_bus;

    uint32_t bmi088_accel_cs;
    uint32_t bmi088_gyro_cs;
    uint32_t vl53l1x_interrupt_pin;
    uint32_t vl53l1x_shutdown_pin;
    uint32_t door_switch_pin;
    uint32_t can_transceiver_standby_pin;
    uint32_t fsr_adc_channel;
} board_devices_t;

const board_devices_t *board_devices_get(void);

#endif
