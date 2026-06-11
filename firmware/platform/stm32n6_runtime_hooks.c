#include "runtime_hooks.h"

/* Weak defaults keep the application layer linkable before a board port is selected. */

#if defined(__GNUC__)
#define RUNTIME_WEAK __attribute__((weak))
#else
#define RUNTIME_WEAK
#endif

RUNTIME_WEAK bool runtime_board_init(void)
{
    return false;
}

RUNTIME_WEAK uint32_t runtime_time_ms(void)
{
    return 0U;
}

RUNTIME_WEAK bool runtime_sensor_read(occupancy_inputs_t *inputs)
{
    (void)inputs;
    return false;
}

RUNTIME_WEAK bool runtime_ai_infer(ai_person_result_t *result)
{
    (void)result;
    return false;
}

RUNTIME_WEAK void runtime_actuator_apply(const actuator_command_t *command)
{
    (void)command;
}

RUNTIME_WEAK void runtime_watchdog_feed(void)
{
}

RUNTIME_WEAK void runtime_log_text(const char *text)
{
    (void)text;
}

RUNTIME_WEAK bool runtime_upgrade_begin(uint32_t image_length, uint32_t image_crc32)
{
    (void)image_length;
    (void)image_crc32;
    return false;
}

RUNTIME_WEAK bool runtime_upgrade_write_block(
    uint16_t block_index, const uint8_t *data, uint16_t length, uint32_t block_crc32)
{
    (void)block_index;
    (void)data;
    (void)length;
    (void)block_crc32;
    return false;
}

RUNTIME_WEAK bool runtime_upgrade_finish(void)
{
    return false;
}

RUNTIME_WEAK void runtime_upgrade_cancel(void)
{
}
