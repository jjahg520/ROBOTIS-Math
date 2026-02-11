#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>

extern "C" {
#include "eg_frame_protocol.h"
#include "eg_ring_buffer.h"
}

#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      std::cerr << "Check failed: " #expr << " at " << __FILE__ << ":"        \
                << __LINE__ << std::endl;                                      \
      return false;                                                            \
    }                                                                          \
  } while (0)

static bool test_build_and_parse_frame() {
  const uint8_t payload[] = {0x10U, 0x20U, 0x30U};
  uint8_t frame[128] = {0U};
  const size_t frame_len =
      eg_frame_build(0x01U, payload, sizeof(payload), frame, sizeof(frame));
  CHECK(frame_len == 9U);

  eg_frame_parser_t parser;
  eg_frame_parser_init(&parser);

  eg_frame_t out = {};
  eg_parse_result_t result = EG_PARSE_IN_PROGRESS;
  for (size_t i = 0U; i < frame_len; ++i) {
    result = eg_frame_parser_consume(&parser, frame[i], &out);
    if (i + 1U < frame_len) {
      CHECK(result == EG_PARSE_IN_PROGRESS);
    }
  }

  CHECK(result == EG_PARSE_FRAME_READY);
  CHECK(out.len == sizeof(payload));
  CHECK(out.type == 0x01U);
  CHECK(std::memcmp(out.payload, payload, sizeof(payload)) == 0);
  return true;
}

static bool test_noise_then_valid_frame() {
  const uint8_t payload[] = {0x33U, 0x44U};
  uint8_t frame[128] = {0U};
  const size_t frame_len =
      eg_frame_build(0x02U, payload, sizeof(payload), frame, sizeof(frame));
  CHECK(frame_len == 8U);

  const uint8_t noise[] = {0x00U, 0xFFU, 0x12U, 0xAAU, 0x01U};
  eg_frame_parser_t parser;
  eg_frame_parser_init(&parser);
  eg_frame_t out = {};

  for (size_t i = 0U; i < sizeof(noise); ++i) {
    const eg_parse_result_t result =
        eg_frame_parser_consume(&parser, noise[i], &out);
    CHECK(result == EG_PARSE_IN_PROGRESS);
  }

  eg_parse_result_t result = EG_PARSE_IN_PROGRESS;
  for (size_t i = 0U; i < frame_len; ++i) {
    result = eg_frame_parser_consume(&parser, frame[i], &out);
  }

  CHECK(result == EG_PARSE_FRAME_READY);
  CHECK(out.type == 0x02U);
  CHECK(out.len == sizeof(payload));
  CHECK(std::memcmp(out.payload, payload, sizeof(payload)) == 0);
  return true;
}

static bool test_crc_error_and_recovery() {
  const uint8_t payload[] = {0x99U, 0x88U, 0x77U};
  uint8_t frame[128] = {0U};
  const size_t frame_len =
      eg_frame_build(0x03U, payload, sizeof(payload), frame, sizeof(frame));
  CHECK(frame_len == 9U);

  frame[frame_len - 1U] ^= 0x01U;  // break CRC

  eg_frame_parser_t parser;
  eg_frame_parser_init(&parser);
  eg_frame_t out = {};
  eg_parse_result_t result = EG_PARSE_IN_PROGRESS;
  for (size_t i = 0U; i < frame_len; ++i) {
    result = eg_frame_parser_consume(&parser, frame[i], &out);
  }
  CHECK(result == EG_PARSE_CRC_ERROR);

  // Feed a new valid frame after CRC failure and ensure parser recovers.
  const uint8_t payload2[] = {0xABU};
  uint8_t frame2[32] = {0U};
  const size_t frame2_len =
      eg_frame_build(0x04U, payload2, sizeof(payload2), frame2, sizeof(frame2));
  CHECK(frame2_len == 7U);

  for (size_t i = 0U; i < frame2_len; ++i) {
    result = eg_frame_parser_consume(&parser, frame2[i], &out);
  }

  CHECK(result == EG_PARSE_FRAME_READY);
  CHECK(out.type == 0x04U);
  CHECK(out.len == sizeof(payload2));
  CHECK(out.payload[0] == payload2[0]);
  return true;
}

static bool test_zero_length_payload() {
  uint8_t frame[32] = {0U};
  const size_t frame_len = eg_frame_build(0x7EU, nullptr, 0U, frame, sizeof(frame));
  CHECK(frame_len == 6U);

  eg_frame_parser_t parser;
  eg_frame_parser_init(&parser);
  eg_frame_t out = {};

  eg_parse_result_t result = EG_PARSE_IN_PROGRESS;
  for (size_t i = 0U; i < frame_len; ++i) {
    result = eg_frame_parser_consume(&parser, frame[i], &out);
  }

  CHECK(result == EG_PARSE_FRAME_READY);
  CHECK(out.type == 0x7EU);
  CHECK(out.len == 0U);
  return true;
}

static bool test_ring_buffer_basic() {
  uint8_t storage[4] = {0U};
  eg_ring_buffer_t rb;
  CHECK(eg_ring_buffer_init(&rb, storage, sizeof(storage)));
  CHECK(eg_ring_buffer_is_empty(&rb));
  CHECK(!eg_ring_buffer_is_full(&rb));

  CHECK(eg_ring_buffer_push(&rb, 1U));
  CHECK(eg_ring_buffer_push(&rb, 2U));
  CHECK(eg_ring_buffer_push(&rb, 3U));
  CHECK(eg_ring_buffer_push(&rb, 4U));
  CHECK(eg_ring_buffer_is_full(&rb));
  CHECK(!eg_ring_buffer_push(&rb, 5U));

  uint8_t value = 0U;
  CHECK(eg_ring_buffer_pop(&rb, &value) && value == 1U);
  CHECK(eg_ring_buffer_pop(&rb, &value) && value == 2U);
  CHECK(eg_ring_buffer_pop(&rb, &value) && value == 3U);
  CHECK(eg_ring_buffer_pop(&rb, &value) && value == 4U);
  CHECK(eg_ring_buffer_is_empty(&rb));
  CHECK(!eg_ring_buffer_pop(&rb, &value));
  return true;
}

int main() {
  CHECK(test_build_and_parse_frame());
  CHECK(test_noise_then_valid_frame());
  CHECK(test_crc_error_and_recovery());
  CHECK(test_zero_length_payload());
  CHECK(test_ring_buffer_basic());
  std::cout << "All frame protocol tests passed." << std::endl;
  return 0;
}
