#ifndef EG_RING_BUFFER_H
#define EG_RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint8_t *buffer;
  size_t capacity;
  size_t head;
  size_t tail;
  size_t size;
} eg_ring_buffer_t;

bool eg_ring_buffer_init(eg_ring_buffer_t *rb, uint8_t *memory, size_t capacity);
bool eg_ring_buffer_push(eg_ring_buffer_t *rb, uint8_t value);
bool eg_ring_buffer_pop(eg_ring_buffer_t *rb, uint8_t *value);
bool eg_ring_buffer_is_empty(const eg_ring_buffer_t *rb);
bool eg_ring_buffer_is_full(const eg_ring_buffer_t *rb);
size_t eg_ring_buffer_size(const eg_ring_buffer_t *rb);

#ifdef __cplusplus
}
#endif

#endif  // EG_RING_BUFFER_H
