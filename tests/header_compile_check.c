#include "board_devices.h"
#include "sensor_snapshot.h"
#include "tmp117.h"
#include "vl53l1x_adapter.h"
#include "bmi088_adapter.h"
#include "fsr406.h"
#include "door_switch.h"
#include "w25q128jv.h"
#include "can_transceiver.h"

int main(void)
{
    sensor_snapshot_t snapshot = {0};
    board_devices_t board = {0};

    return (int)(snapshot.sequence + board.fsr_adc_channel);
}

