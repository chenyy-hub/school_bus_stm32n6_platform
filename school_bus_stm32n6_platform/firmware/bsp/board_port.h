#ifndef SCHOOL_BUS_BOARD_PORT_H
#define SCHOOL_BUS_BOARD_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ai_person_detector.h"
#include "driver_status.h"

typedef enum {
    BOARD_INPUT_DOOR_CLOSED = 0,
    BOARD_INPUT_IGNITION,
    BOARD_INPUT_ALARM_RESET
} board_digital_input_t;

typedef enum {
    BOARD_OUTPUT_BUZZER = 0,
    BOARD_OUTPUT_ALARM_LED,
    BOARD_OUTPUT_WARNING_LED,
    BOARD_OUTPUT_CAN_STANDBY
} board_digital_output_t;

bool board_port_init(void);
uint32_t board_port_time_ms(void);
void board_port_delay_ms(uint32_t delay_ms);

driver_status_t board_port_i2c_read(uint8_t address_7bit, uint16_t reg, uint8_t reg_size,
                                    uint8_t *data, size_t length, uint32_t timeout_ms);
driver_status_t board_port_i2c_write(uint8_t address_7bit, uint16_t reg, uint8_t reg_size,
                                     const uint8_t *data, size_t length, uint32_t timeout_ms);
driver_status_t board_port_spi_transfer(uint32_t chip_select, const uint8_t *tx, uint8_t *rx,
                                        size_t length, uint32_t timeout_ms);
driver_status_t board_port_adc_read_fsr(uint16_t *raw_adc);
driver_status_t board_port_digital_read(board_digital_input_t input, bool *level);
driver_status_t board_port_digital_write(board_digital_output_t output, bool level);
driver_status_t board_port_wheel_counter_read(uint32_t *pulse_count);

driver_status_t board_port_fdcan_send(uint32_t can_id, const uint8_t *data, size_t length);
driver_status_t board_port_fdcan_receive(uint32_t *can_id, uint8_t *data, size_t capacity,
                                         size_t *length);

driver_status_t board_port_flash_read(uint32_t address, uint8_t *data, size_t length);
driver_status_t board_port_flash_program(uint32_t address, const uint8_t *data, size_t length);
driver_status_t board_port_flash_erase_sector(uint32_t address);

bool board_port_camera_start(void);
bool board_port_ai_start(void);
bool board_port_ai_infer(ai_detection_t *detections, size_t capacity, size_t *count);

void board_port_watchdog_feed(void);
void board_port_log(const char *text);

#endif

