#ifndef EG_FRAME_PROTOCOL_H
#define EG_FRAME_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
  EG_SOF1 = 0xAA,
  EG_SOF2 = 0x55,
  EG_MAX_PAYLOAD_LEN = 64
};

typedef struct {
  uint8_t len;
  uint8_t type;
  uint8_t payload[EG_MAX_PAYLOAD_LEN];
} eg_frame_t;

typedef enum {
  EG_PARSE_IN_PROGRESS = 0,
  EG_PARSE_FRAME_READY = 1,
  EG_PARSE_CRC_ERROR = 2,
  EG_PARSE_FORMAT_ERROR = 3
} eg_parse_result_t;

typedef enum {
  EG_STATE_WAIT_SOF1 = 0,
  EG_STATE_WAIT_SOF2 = 1,
  EG_STATE_READ_LEN = 2,
  EG_STATE_READ_TYPE = 3,
  EG_STATE_READ_PAYLOAD = 4,
  EG_STATE_READ_CRC_LO = 5,
  EG_STATE_READ_CRC_HI = 6
} eg_parser_state_t;

typedef struct {
  eg_parser_state_t state;
  eg_frame_t frame;
  uint8_t payload_index;
  uint8_t crc_low;
} eg_frame_parser_t;

void eg_frame_parser_init(eg_frame_parser_t *parser);
void eg_frame_parser_reset(eg_frame_parser_t *parser);
eg_parse_result_t eg_frame_parser_consume(
    eg_frame_parser_t *parser, uint8_t byte, eg_frame_t *out_frame);

uint16_t eg_crc16(const uint8_t *data, size_t len);
size_t eg_frame_build(
    uint8_t type,
    const uint8_t *payload,
    uint8_t payload_len,
    uint8_t *out_bytes,
    size_t out_capacity);

#ifdef __cplusplus
}
#endif

#endif  // EG_FRAME_PROTOCOL_H
