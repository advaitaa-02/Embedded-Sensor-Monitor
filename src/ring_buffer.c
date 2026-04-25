/**
 * @file ring_buffer.c
 * @brief Generic circular buffer - the workhorse of embedded data pipelines
 *
 * Stores fixed-size elements using caller-provided storage.
 * Volatile indices ensure safe use from interrupt context.
 */
#include "ring_buffer.h"
#include <string.h>

bool rb_init(ring_buffer_t *rb, void *storage,
             size_t element_size, size_t capacity) {
    if (!rb || !storage || element_size == 0 || capacity == 0)
        return false;
    if (capacity > RING_BUFFER_MAX_SIZE)
        return false;

    rb->buffer       = (uint8_t *)storage;
    rb->element_size = element_size;
    rb->capacity     = capacity;
    rb->head         = 0;
    rb->tail         = 0;
    rb->count        = 0;
    return true;
}

bool rb_push(ring_buffer_t *rb, const void *element) {
    if (!rb || !element || rb_is_full(rb))
        return false;

    memcpy(&rb->buffer[rb->head * rb->element_size],
           element, rb->element_size);
    rb->head = (rb->head + 1) % rb->capacity;
    rb->count++;
    return true;
}

bool rb_pop(ring_buffer_t *rb, void *element) {
    if (!rb || !element || rb_is_empty(rb))
        return false;

    memcpy(element,
           &rb->buffer[rb->tail * rb->element_size],
           rb->element_size);
    rb->tail = (rb->tail + 1) % rb->capacity;
    rb->count--;
    return true;
}

bool rb_peek(const ring_buffer_t *rb, void *element) {
    if (!rb || !element || rb_is_empty(rb))
        return false;
    memcpy(element,
           &rb->buffer[rb->tail * rb->element_size],
           rb->element_size);
    return true;
}

bool   rb_is_full(const ring_buffer_t *rb)  { return rb ? rb->count >= rb->capacity : true;  }
bool   rb_is_empty(const ring_buffer_t *rb) { return rb ? rb->count == 0 : true;             }
size_t rb_count(const ring_buffer_t *rb)    { return rb ? rb->count : 0;                     }
size_t rb_free_space(const ring_buffer_t *rb){ return rb ? rb->capacity - rb->count : 0;     }

void rb_flush(ring_buffer_t *rb) {
    if (!rb) return;
    rb->head  = 0;
    rb->tail  = 0;
    rb->count = 0;
}
