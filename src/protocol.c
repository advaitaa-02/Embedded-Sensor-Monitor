/**
 * @file protocol.c
 * @brief UART frame builder and byte-by-byte parser
 *
 * Implements a robust framing protocol with:
 *  - Start/end delimiters
 *  - Byte-stuffing escape sequences
 *  - CRC-8 integrity check
 */
#include "protocol.h"
#include "crc8.h"
#include <string.h>

static bool needs_escape(uint8_t byte) {
    return (byte == PROTO_START_BYTE ||
            byte == PROTO_END_BYTE   ||
            byte == PROTO_ESCAPE_BYTE);
}

/* ---- Parser ---- */

void proto_parser_init(proto_parser_t *parser) {
    if (!parser) return;
    memset(parser, 0, sizeof(*parser));
    parser->state = PARSE_WAIT_START;
}

bool proto_parser_feed(proto_parser_t *parser, uint8_t byte) {
    if (!parser) return false;

    /* Handle escape in any state except WAIT_START */
    if (parser->state != PARSE_WAIT_START &&
        parser->state != PARSE_ESCAPE     &&
        byte == PROTO_ESCAPE_BYTE) {
        parser->saved_state = parser->state;
        parser->state       = PARSE_ESCAPE;
        return false;
    }

    if (parser->state == PARSE_ESCAPE) {
        byte           ^= PROTO_ESCAPE_XOR;
        parser->state   = parser->saved_state;
    }

    switch (parser->state) {
    case PARSE_WAIT_START:
        if (byte == PROTO_START_BYTE) {
            parser->state = PARSE_LENGTH;
            parser->index = 0;
        }
        break;

    case PARSE_LENGTH:
        if (byte > PROTO_MAX_PAYLOAD) {
            parser->state = PARSE_WAIT_START;
            parser->frames_err++;
        } else {
            parser->length = byte;
            parser->state  = PARSE_DATA;
        }
        break;

    case PARSE_DATA:
        parser->raw[parser->index++] = byte;
        if (parser->index >= (uint8_t)(parser->length + 1))  /* +1 for CMD */
            parser->state = PARSE_CRC;
        break;

    case PARSE_CRC: {
        uint8_t computed = crc8_compute(parser->raw, parser->index);
        if (computed == byte) {
            parser->state = PARSE_WAIT_END;
        } else {
            parser->frames_err++;
            parser->state = PARSE_WAIT_START;
        }
        break;
    }

    case PARSE_WAIT_END:
        if (byte == PROTO_END_BYTE) {
            parser->frames_ok++;
            parser->state = PARSE_WAIT_START;
            return true;            /* complete frame ready */
        }
        parser->frames_err++;
        parser->state = PARSE_WAIT_START;
        break;

    default:
        parser->state = PARSE_WAIT_START;
        break;
    }
    return false;
}

bool proto_parser_get_frame(proto_parser_t *parser, proto_frame_t *frame) {
    if (!parser || !frame) return false;

    frame->cmd         = parser->raw[0];
    frame->payload_len = parser->index - 1;
    if (frame->payload_len > 0)
        memcpy(frame->payload, &parser->raw[1], frame->payload_len);
    frame->valid = true;
    return true;
}

/* ---- Frame builder ---- */

uint16_t proto_build_frame(uint8_t cmd, const uint8_t *payload,
                           uint8_t payload_len, uint8_t *out,
                           uint16_t buf_size) {
    if (!out || buf_size < 5 || payload_len > PROTO_MAX_PAYLOAD)
        return 0;

    uint16_t pos = 0;

    /* START delimiter (literal, never escaped) */
    out[pos++] = PROTO_START_BYTE;

    /* LENGTH (may need escaping) */
    if (needs_escape(payload_len)) {
        if (pos + 2 > buf_size) return 0;
        out[pos++] = PROTO_ESCAPE_BYTE;
        out[pos++] = payload_len ^ PROTO_ESCAPE_XOR;
    } else {
        out[pos++] = payload_len;
    }

    /* Build CRC input: CMD + PAYLOAD */
    uint8_t crc_buf[PROTO_MAX_PAYLOAD + 1];
    crc_buf[0] = cmd;
    if (payload && payload_len > 0)
        memcpy(&crc_buf[1], payload, payload_len);

    /* CMD */
    if (needs_escape(cmd)) {
        if (pos + 2 > buf_size) return 0;
        out[pos++] = PROTO_ESCAPE_BYTE;
        out[pos++] = cmd ^ PROTO_ESCAPE_XOR;
    } else {
        out[pos++] = cmd;
    }

    /* PAYLOAD bytes */
    for (uint8_t i = 0; i < payload_len; i++) {
        if (needs_escape(payload[i])) {
            if (pos + 2 > buf_size) return 0;
            out[pos++] = PROTO_ESCAPE_BYTE;
            out[pos++] = payload[i] ^ PROTO_ESCAPE_XOR;
        } else {
            if (pos + 1 > buf_size) return 0;
            out[pos++] = payload[i];
        }
    }

    /* CRC8 over CMD+PAYLOAD (raw, unescaped) */
    uint8_t crc = crc8_compute(crc_buf, payload_len + 1);
    if (needs_escape(crc)) {
        if (pos + 2 > buf_size) return 0;
        out[pos++] = PROTO_ESCAPE_BYTE;
        out[pos++] = crc ^ PROTO_ESCAPE_XOR;
    } else {
        if (pos + 1 > buf_size) return 0;
        out[pos++] = crc;
    }

    /* END delimiter */
    if (pos + 1 > buf_size) return 0;
    out[pos++] = PROTO_END_BYTE;

    return pos;
}
