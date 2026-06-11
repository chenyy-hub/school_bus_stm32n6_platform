#ifndef SCHOOL_BUS_PROTOCOL_H
#define SCHOOL_BUS_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "driver_status.h"

#define PROTOCOL_SOF_0               0xAAU
#define PROTOCOL_SOF_1               0x55U
#define PROTOCOL_VERSION             1U
#define PROTOCOL_MAX_PAYLOAD         256U
#define PROTOCOL_HEADER_SIZE         8U
#define PROTOCOL_MAX_FRAME_SIZE      (PROTOCOL_HEADER_SIZE + PROTOCOL_MAX_PAYLOAD + 2U)

typedef enum {
    MSG_HEARTBEAT = 1,
    MSG_AI_RESULT,
    MSG_VEHICLE_STATE,
    MSG_DTC_QUERY,
    MSG_UPGRADE_BEGIN,
    MSG_UPGRADE_BLOCK,
    MSG_UPGRADE_FINISH,
    MSG_UPGRADE_CANCEL
} protocol_message_type_t;

typedef struct {
    uint8_t version;
    uint8_t type;
    uint16_t sequence;
    uint16_t length;
    uint8_t payload[PROTOCOL_MAX_PAYLOAD];
} protocol_frame_t;

typedef struct {
    uint8_t buffer[PROTOCOL_MAX_FRAME_SIZE];
    size_t received;
    size_t expected;
    uint32_t valid_frames;
    uint32_t crc_errors;
    uint32_t length_errors;
} protocol_parser_t;

uint16_t protocol_crc16_ccitt(const uint8_t *data, size_t length);
driver_status_t protocol_encode(
    const protocol_frame_t *frame,
    uint8_t *output,
    size_t capacity,
    size_t *output_length);
void protocol_parser_init(protocol_parser_t *parser);
bool protocol_parser_push(protocol_parser_t *parser, uint8_t byte, protocol_frame_t *frame);

#endif
