#ifndef SCHOOL_BUS_FREERTOS_APPLICATION_H
#define SCHOOL_BUS_FREERTOS_APPLICATION_H

#include <stdbool.h>
#include <stdint.h>
#include "occupancy_inputs.h"

/* 在 CubeMX 生成的 main() 完成 HAL/时钟初始化后调用。 */
bool freertos_application_start(void);
void MX_SchoolBus_FreeRTOS_Init(void);

/* 车辆状态采集模块或 CAN 接收任务在任务上下文调用。 */
void freertos_application_set_vehicle_state(bool engine_on, bool vehicle_stopped);

/* UART DMA/IDLE 或其他字节流接收中断可以调用此 FromISR 入口。 */
void freertos_application_rx_byte_from_isr(uint8_t byte);

/* 外部中断只发布事件，不在 ISR 中延时、显示或执行安全判断。 */
void freertos_application_door_level_from_isr(bool level);

#endif
