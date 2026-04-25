/**
 * @file protocol.h
 * @brief UART protocol handler with framing, escaping, and CRC8
 *
 * Frame format:
 *   [START 0x7E] [LEN] [CMD] [PAYLOAD...] [CRC8] [END 0x7F]
 *
 * Escape sequence: 0x7D followed by (byte XOR 0x20)
 * Escaped bytes:   0x7E, 0x7F, 0x7D
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

#define PROTO_START_BYTE    0x7E
#define PROTO_END_BYTE      0x7F
#define PROTO_ESCAPE_BYTE   0x7D
#define PROTO_ESCAPE_XOR    0x20

#define PROTO_MAX_PAYLOAD   128
#define PROTO_MAX_FRAME     (PROTO_MAX_PAYLOAD + 6)

/* Command IDs */
#define CMD_SENSOR_DATA     0x01
#define CMD_SYSTEM_STATUS   0x02
#define CMD_ALERT           0x03
#define CMD_ACK             0x10
#define CMD_CONFIG_SET      0x20
#define CMD_CONFIG_GET      0x21

typedef enum {
    PARSE_WAIT_START,
    PARSE_LENGTH,
    PARSE_DATA,
    PARSE_CRC,
    PARSE_WAIT_END,
    PARSE_ESCAPE
} proto_parse_state_t;

typedef struct {
    uint8_t  cmd;
    uint8_t  payload[PROTO_MAX_PAYLOAD];
    uint8_t  payload_len;
    uint8_t  crc;
    bool     valid;
} proto_frame_t;

typedef struct {
    proto_parse_state_t state;
    proto_parse_state_t saved_state;
    uint8_t  length;
    uint8_t  index;
    uint8_t  raw[PROTO_MAX_PAYLOAD + 1];    /* cmd + payload */
    uint32_t frames_ok;
    uint32_t frames_err;
} proto_parser_t;

void     proto_parser_init(proto_parser_t *parser);
bool     proto_parser_feed(proto_parser_t *parser, uint8_t byte);
bool     proto_parser_get_frame(proto_parser_t *parser, proto_frame_t *frame);
uint16_t proto_build_frame(uint8_t cmd, const uint8_t *payload,
                           uint8_t payload_len, uint8_t *out_buf,
                           uint16_t buf_size);

#endif /* PROTOCOL_H */
