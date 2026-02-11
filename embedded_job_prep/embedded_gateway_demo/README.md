# embedded-gateway-demo

Minimal embedded communication demo for interview showcase.

## Focus

- Byte-stream frame parser state machine
- CRC16 integrity check
- Ring buffer for producer/consumer decoupling
- Host-side unit tests (no hardware required)

## Frame format

```text
SOF1  SOF2  LEN  TYPE  PAYLOAD[LEN]  CRC16_LO  CRC16_HI
0xAA  0x55  1B   1B    0..64 bytes   1B        1B
```

CRC16 is calculated over:

```text
LEN + TYPE + PAYLOAD
```

## Build and test

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Why this matters in interviews

This is a direct proof of communication reliability thinking:

- Handles noise bytes before valid frames
- Handles partial frames from stream input
- Rejects CRC-corrupted frames
- Exposes clear error codes for observability
