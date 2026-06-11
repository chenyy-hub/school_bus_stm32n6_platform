#include "protocol.h"
#include <string.h>

uint16_t protocol_crc16_ccitt(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xFFFFU;
    size_t i;
    uint8_t bit;

    if (data == NULL) {
        return crc;
    }
    for (i = 0U; i < length; ++i) {
        crc ^= (uint16_t)data[i] << 8U;
        for (bit = 0U; bit < 8U; ++bit) {
            crc = (crc & 0x8000U) ? (uint16_t)((crc << 1U) ^ 0x1021U) :
                                    (uint16_t)(crc << 1U);
        }
    }
    return crc;
}

driver_status_t protocol_encode(
    const protocol_frame_t *frame,
    uint8_t *output,
    size_t capacity,
    size_t *output_length)
{
    size_t total;
    uint16_t crc;

    if ((frame == NULL) || (output == NULL) || (output_length == NULL)) {
        return DRIVER_ERROR_ARGUMENT;
    }
    if (frame->length > PROTOCOL_MAX_PAYLOAD) {
        return DRIVER_ERROR_RANGE;
    }
    total = PROTOCOL_HEADER_SIZE + frame->length + 2U;
    if (capacity < total) {
        return DRIVER_ERROR_RANGE;
    }
    output[0] = PROTOCOL_SOF_0;
    output[1] = PROTOCOL_SOF_1;
    output[2] = frame->version;
    output[3] = frame->type;
    output[4] = (uint8_t)(frame->sequence & 0xFFU);
    output[5] = (uint8_t)(frame->sequence >> 8U);
    output[6] = (uint8_t)(frame->length & 0xFFU);
    output[7] = (uint8_t)(frame->length >> 8U);
    memcpy(&output[8], frame->payload, frame->length);
    crc = protocol_crc16_ccitt(output, PROTOCOL_HEADER_SIZE + frame->length);
    output[8U + frame->length] = (uint8_t)(crc & 0xFFU);
    output[9U + frame->length] = (uint8_t)(crc >> 8U);
    *output_length = total;
    return DRIVER_OK;
}

void protocol_parser_init(protocol_parser_t *parser)
{
    if (parser != NULL) {
        memset(parser, 0, sizeof(*parser));
    }
}

static void restart_from_byte(protocol_parser_t *parser, uint8_t byte)
{
    parser->received = 0U;
    parser->expected = 0U;
    if (byte == PROTOCOL_SOF_0) {
        parser->buffer[0] = byte;
        parser->received = 1U;
    }
}

bool protocol_parser_push(protocol_parser_t *parser, uint8_t byte, protocol_frame_t *frame)
{
    uint16_t length;
    uint16_t actual_crc;
    uint16_t expected_crc;

    if ((parser == NULL) || (frame == NULL)) {
        return false;
    }
    if ((parser->received == 0U) && (byte != PROTOCOL_SOF_0)) {
        return false;
    }
    if ((parser->received == 1U) && (byte != PROTOCOL_SOF_1)) {
        restart_from_byte(parser, byte);
        return false;
    }
    parser->buffer[parser->received++] = byte;
    if (parser->received == PROTOCOL_HEADER_SIZE) {
        length = (uint16_t)parser->buffer[6] | ((uint16_t)parser->buffer[7] << 8U);
        if (length > PROTOCOL_MAX_PAYLOAD) {
            ++parser->length_errors;
            restart_from_byte(parser, byte);
            return false;
        }
        parser->expected = PROTOCOL_HEADER_SIZE + length + 2U;
    }
    if ((parser->expected == 0U) || (parser->received < parser->expected)) {
        return false;
    }

    actual_crc = protocol_crc16_ccitt(parser->buffer, parser->expected - 2U);
    expected_crc = (uint16_t)parser->buffer[parser->expected - 2U] |
                   ((uint16_t)parser->buffer[parser->expected - 1U] << 8U);
    if (actual_crc != expected_crc) {
        ++parser->crc_errors;
        restart_from_byte(parser, byte);
        return false;
    }

    frame->version = parser->buffer[2];
    frame->type = parser->buffer[3];
    frame->sequence = (uint16_t)parser->buffer[4] | ((uint16_t)parser->buffer[5] << 8U);
    frame->length = (uint16_t)parser->buffer[6] | ((uint16_t)parser->buffer[7] << 8U);
    memcpy(frame->payload, &parser->buffer[8], frame->length);
    ++parser->valid_frames;
    parser->received = 0U;
    parser->expected = 0U;
    return true;
}
