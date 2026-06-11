#ifndef SCHOOL_BUS_RUNTIME_HOOKS_H
#define SCHOOL_BUS_RUNTIME_HOOKS_H

#include <stdbool.h>
#include <stdint.h>
#include "actuator_arbitrator.h"
#include "occupancy_inputs.h"

/*
 * 这些函数由 STM32N6570-DK Cube 工程实现。
 * FreeRTOS 任务层只调用这些接口，不直接依赖具体 HAL 句柄。
 */

bool runtime_board_init(void);
uint32_t runtime_time_ms(void);
bool runtime_sensor_read(occupancy_inputs_t *inputs);
bool runtime_ai_infer(ai_person_result_t *result);
void runtime_actuator_apply(const actuator_command_t *command);
void runtime_watchdog_feed(void);
void runtime_log_text(const char *text);
bool runtime_upgrade_begin(uint32_t image_length, uint32_t image_crc32);
bool runtime_upgrade_write_block(
    uint16_t block_index, const uint8_t *data, uint16_t length, uint32_t block_crc32);
bool runtime_upgrade_finish(void);
void runtime_upgrade_cancel(void);

#endif
