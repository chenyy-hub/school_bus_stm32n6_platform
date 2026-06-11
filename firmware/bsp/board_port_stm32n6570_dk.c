#include "board_port.h"

/*
 * STM32N6570-DK board port.
 *
 * This file intentionally builds without STM32Cube headers. The target
 * application replaces these fail-closed functions with the HAL-backed
 * implementation associated with its .ioc configuration.
 */

bool board_port_init(void) { return false; }
uint32_t board_port_time_ms(void) { return 0U; }
void board_port_delay_ms(uint32_t delay_ms) { (void)delay_ms; }

driver_status_t board_port_i2c_read(uint8_t address_7bit, uint16_t reg, uint8_t reg_size,
                                    uint8_t *data, size_t length, uint32_t timeout_ms)
{
    (void)address_7bit; (void)reg; (void)reg_size; (void)data; (void)length; (void)timeout_ms;
    return DRIVER_ERROR_IO;
}

driver_status_t board_port_i2c_write(uint8_t address_7bit, uint16_t reg, uint8_t reg_size,
                                     const uint8_t *data, size_t length, uint32_t timeout_ms)
{
    (void)address_7bit; (void)reg; (void)reg_size; (void)data; (void)length; (void)timeout_ms;
    return DRIVER_ERROR_IO;
}

driver_status_t board_port_spi_transfer(uint32_t chip_select, const uint8_t *tx, uint8_t *rx,
                                        size_t length, uint32_t timeout_ms)
{
    (void)chip_select; (void)tx; (void)rx; (void)length; (void)timeout_ms;
    return DRIVER_ERROR_IO;
}

driver_status_t board_port_adc_read_fsr(uint16_t *raw_adc)
{ (void)raw_adc; return DRIVER_ERROR_IO; }
driver_status_t board_port_digital_read(board_digital_input_t input, bool *level)
{ (void)input; (void)level; return DRIVER_ERROR_IO; }
driver_status_t board_port_digital_write(board_digital_output_t output, bool level)
{ (void)output; (void)level; return DRIVER_ERROR_IO; }
driver_status_t board_port_wheel_counter_read(uint32_t *pulse_count)
{ (void)pulse_count; return DRIVER_ERROR_IO; }
driver_status_t board_port_fdcan_send(uint32_t can_id, const uint8_t *data, size_t length)
{ (void)can_id; (void)data; (void)length; return DRIVER_ERROR_IO; }
driver_status_t board_port_fdcan_receive(uint32_t *can_id, uint8_t *data, size_t capacity,
                                         size_t *length)
{ (void)can_id; (void)data; (void)capacity; (void)length; return DRIVER_ERROR_IO; }
driver_status_t board_port_flash_read(uint32_t address, uint8_t *data, size_t length)
{ (void)address; (void)data; (void)length; return DRIVER_ERROR_IO; }
driver_status_t board_port_flash_program(uint32_t address, const uint8_t *data, size_t length)
{ (void)address; (void)data; (void)length; return DRIVER_ERROR_IO; }
driver_status_t board_port_flash_erase_sector(uint32_t address)
{ (void)address; return DRIVER_ERROR_IO; }
bool board_port_camera_start(void) { return false; }
bool board_port_ai_start(void) { return false; }
bool board_port_ai_infer(ai_detection_t *detections, size_t capacity, size_t *count)
{ (void)detections; (void)capacity; (void)count; return false; }
void board_port_watchdog_feed(void) {}
void board_port_log(const char *text) { (void)text; }
