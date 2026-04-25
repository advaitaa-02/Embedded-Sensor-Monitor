/**
 * @file ring_buffer.h
 * @brief ISR-safe circular buffer implementation
 *
 * Generic ring buffer that stores fixed-size elements.
 * Uses volatile indices for safe access from ISR context.
 */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define RING_BUFFER_MAX_SIZE  256

typedef struct {
    uint8_t  *buffer;
    size_t    element_size;
    size_t    capacity;
    volatile size_t head;       /* write index  (volatile for ISR safety) */
    volatile size_t tail;       /* read index   */
    volatile size_t count;      /* element count */
} ring_buffer_t;

bool   rb_init(ring_buffer_t *rb, void *storage, size_t element_size, size_t capacity);
bool   rb_push(ring_buffer_t *rb, const void *element);
bool   rb_pop(ring_buffer_t *rb, void *element);
bool   rb_peek(const ring_buffer_t *rb, void *element);
bool   rb_is_full(const ring_buffer_t *rb);
bool   rb_is_empty(const ring_buffer_t *rb);
size_t rb_count(const ring_buffer_t *rb);
size_t rb_free_space(const ring_buffer_t *rb);
void   rb_flush(ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
