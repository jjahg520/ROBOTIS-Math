#include "eg_ring_buffer.h"

bool eg_ring_buffer_init(eg_ring_buffer_t *rb, uint8_t *memory, size_t capacity) {
  if (rb == NULL || memory == NULL || capacity == 0U) {
    return false;
  }

  rb->buffer = memory;
  rb->capacity = capacity;
  rb->head = 0U;
  rb->tail = 0U;
  rb->size = 0U;
  return true;
}

bool eg_ring_buffer_push(eg_ring_buffer_t *rb, uint8_t value) {
  if (rb == NULL || rb->buffer == NULL || rb->capacity == 0U) {
    return false;
  }
  if (rb->size == rb->capacity) {
    return false;
  }

  rb->buffer[rb->head] = value;
  rb->head = (rb->head + 1U) % rb->capacity;
  rb->size++;
  return true;
}

bool eg_ring_buffer_pop(eg_ring_buffer_t *rb, uint8_t *value) {
  if (rb == NULL || value == NULL || rb->buffer == NULL || rb->capacity == 0U) {
    return false;
  }
  if (rb->size == 0U) {
    return false;
  }

  *value = rb->buffer[rb->tail];
  rb->tail = (rb->tail + 1U) % rb->capacity;
  rb->size--;
  return true;
}

bool eg_ring_buffer_is_empty(const eg_ring_buffer_t *rb) {
  return rb == NULL || rb->size == 0U;
}

bool eg_ring_buffer_is_full(const eg_ring_buffer_t *rb) {
  return rb != NULL && rb->size == rb->capacity;
}

size_t eg_ring_buffer_size(const eg_ring_buffer_t *rb) {
  if (rb == NULL) {
    return 0U;
  }
  return rb->size;
}
