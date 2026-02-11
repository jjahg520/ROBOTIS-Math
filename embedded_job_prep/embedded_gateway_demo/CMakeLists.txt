cmake_minimum_required(VERSION 3.16)
project(embedded_gateway_demo C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(eg_firmware
  firmware/src/eg_frame_protocol.c
  firmware/src/eg_ring_buffer.c
)

target_include_directories(eg_firmware PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/firmware/include
)

enable_testing()

add_executable(test_frame_protocol
  tests/test_frame_protocol.c
)
target_link_libraries(test_frame_protocol PRIVATE eg_firmware)

add_test(
  NAME frame_protocol_unit_tests
  COMMAND test_frame_protocol
)
