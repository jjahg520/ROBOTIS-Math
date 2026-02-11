#include "eg_frame_protocol.h"

#include <string.h>

static uint16_t eg_frame_crc_from_frame(const eg_frame_t *frame) {
  uint8_t crc_input[2 + EG_MAX_PAYLOAD_LEN];
  size_t crc_len = 0U;

  crc_input[crc_len++] = frame->len;
  crc_input[crc_len++] = frame->type;
  if (frame->len > 0U) {
    memcpy(&crc_input[crc_len], frame->payload, frame->len);
    crc_len += frame->len;
  }

  return eg_crc16(crc_input, crc_len);
}

void eg_frame_parser_init(eg_frame_parser_t *parser) {
  if (parser == NULL) {
    return;
  }
  memset(parser, 0, sizeof(*parser));
  parser->state = EG_STATE_WAIT_SOF1;
}

void eg_frame_parser_reset(eg_frame_parser_t *parser) {
  if (parser == NULL) {
    return;
  }
  parser->state = EG_STATE_WAIT_SOF1;
  parser->payload_index = 0U;
  parser->crc_low = 0U;
  parser->frame.len = 0U;
  parser->frame.type = 0U;
}

eg_parse_result_t eg_frame_parser_consume(
    eg_frame_parser_t *parser, uint8_t byte, eg_frame_t *out_frame) {
  if (parser == NULL) {
    return EG_PARSE_FORMAT_ERROR;
  }

  switch (parser->state) {
    case EG_STATE_WAIT_SOF1:
      if (byte == EG_SOF1) {
        parser->state = EG_STATE_WAIT_SOF2;
      }
      return EG_PARSE_IN_PROGRESS;

    case EG_STATE_WAIT_SOF2:
      if (byte == EG_SOF2) {
        parser->state = EG_STATE_READ_LEN;
      } else if (byte == EG_SOF1) {
        parser->state = EG_STATE_WAIT_SOF2;
      } else {
        parser->state = EG_STATE_WAIT_SOF1;
      }
      return EG_PARSE_IN_PROGRESS;

    case EG_STATE_READ_LEN:
      if (byte > EG_MAX_PAYLOAD_LEN) {
        eg_frame_parser_reset(parser);
        return EG_PARSE_FORMAT_ERROR;
      }
      parser->frame.len = byte;
      parser->payload_index = 0U;
      parser->state = EG_STATE_READ_TYPE;
      return EG_PARSE_IN_PROGRESS;

    case EG_STATE_READ_TYPE:
      parser->frame.type = byte;
      if (parser->frame.len == 0U) {
        parser->state = EG_STATE_READ_CRC_LO;
      } else {
        parser->state = EG_STATE_READ_PAYLOAD;
      }
      return EG_PARSE_IN_PROGRESS;

    case EG_STATE_READ_PAYLOAD:
      parser->frame.payload[parser->payload_index++] = byte;
      if (parser->payload_index >= parser->frame.len) {
        parser->state = EG_STATE_READ_CRC_LO;
      }
      return EG_PARSE_IN_PROGRESS;

    case EG_STATE_READ_CRC_LO:
      parser->crc_low = byte;
      parser->state = EG_STATE_READ_CRC_HI;
      return EG_PARSE_IN_PROGRESS;

    case EG_STATE_READ_CRC_HI: {
      const uint16_t received_crc =
          (uint16_t)parser->crc_low | ((uint16_t)byte << 8U);
      const uint16_t expected_crc = eg_frame_crc_from_frame(&parser->frame);

      if (received_crc == expected_crc) {
        if (out_frame != NULL) {
          *out_frame = parser->frame;
        }
        eg_frame_parser_reset(parser);
        return EG_PARSE_FRAME_READY;
      }

      eg_frame_parser_reset(parser);
      return EG_PARSE_CRC_ERROR;
    }

    default:
      eg_frame_parser_reset(parser);
      return EG_PARSE_FORMAT_ERROR;
  }
}

uint16_t eg_crc16(const uint8_t *data, size_t len) {
  if (data == NULL && len > 0U) {
    return 0U;
  }

  uint16_t crc = 0xFFFFU;
  for (size_t i = 0U; i < len; ++i) {
    crc ^= (uint16_t)data[i];
    for (uint8_t bit = 0U; bit < 8U; ++bit) {
      const uint16_t lsb = crc & 0x0001U;
      crc >>= 1U;
      if (lsb != 0U) {
        crc ^= 0xA001U;
      }
    }
  }
  return crc;
}

size_t eg_frame_build(
    uint8_t type,
    const uint8_t *payload,
    uint8_t payload_len,
    uint8_t *out_bytes,
    size_t out_capacity) {
  if (out_bytes == NULL) {
    return 0U;
  }
  if (payload_len > EG_MAX_PAYLOAD_LEN) {
    return 0U;
  }
  if (payload_len > 0U && payload == NULL) {
    return 0U;
  }

  const size_t frame_len = 2U + 1U + 1U + (size_t)payload_len + 2U;
  if (out_capacity < frame_len) {
    return 0U;
  }

  out_bytes[0] = EG_SOF1;
  out_bytes[1] = EG_SOF2;
  out_bytes[2] = payload_len;
  out_bytes[3] = type;
  if (payload_len > 0U) {
    memcpy(&out_bytes[4], payload, payload_len);
  }

  uint8_t crc_input[2 + EG_MAX_PAYLOAD_LEN];
  size_t crc_len = 0U;
  crc_input[crc_len++] = payload_len;
  crc_input[crc_len++] = type;
  if (payload_len > 0U) {
    memcpy(&crc_input[crc_len], payload, payload_len);
    crc_len += payload_len;
  }

  const uint16_t crc = eg_crc16(crc_input, crc_len);
  out_bytes[4 + payload_len] = (uint8_t)(crc & 0xFFU);
  out_bytes[5 + payload_len] = (uint8_t)((crc >> 8U) & 0xFFU);

  return frame_len;
}
