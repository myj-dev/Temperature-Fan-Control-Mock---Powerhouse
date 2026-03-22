/**
 * @file ring_buffer.h
 * @brief Modern lock-free ring buffer API
 */

#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Configuration: Adjust based on your needs */
#ifndef RB_SIZE_MAX
#define RB_SIZE_MAX UINT16_MAX  /* Max 65535 elements, saves memory on 8-bit */
#endif

/* Size type - change to uint32_t if you need > 65535 elements */
typedef uint16_t rb_size_t;

/**
 * @brief Error codes
 */
typedef enum {
    RB_OK = 0,
    RB_ERR_NULL = -1,      /* NULL pointer argument */
    RB_ERR_SIZE = -2,      /* Invalid size */
    RB_ERR_FULL = -3,      /* Buffer full */
    RB_ERR_EMPTY = -4,     /* Buffer empty */
    RB_ERR_GENERIC = -5    /* Other error */
} rb_err_t;

/**
 * @brief Ring buffer structure
 *
 * Layout optimized for embedded systems:
 * - head/tail are monotonically increasing counters (never wrap)
 * - Actual index = counter & mask (if power-of-2) or counter % size
 * - This allows lock-free SPSC operation without volatile on buffer pointer
 *
 * Size: ~20 bytes on 32-bit systems
 */
typedef struct {
    uint8_t *buffer;           /* Data storage */
    rb_size_t size;            /* Total capacity (elements) */
    size_t elem_size;          /* Size of each element in bytes */
    rb_size_t mask;            /* size-1 for power-of-2 optimization, 0 otherwise */
    rb_size_t head;            /* Write position (monotonic counter) */
    rb_size_t tail;            /* Read position (monotonic counter) */
    bool overwrite_mode;       /* If true, overwrite oldest when full */
} ring_buffer_t;

/* Initialization */
rb_err_t rb_init(ring_buffer_t *rb, void *buffer, rb_size_t size, size_t elem_size);
rb_err_t rb_init_static(ring_buffer_t *rb, void *array, size_t array_size, size_t elem_size);
void rb_reset(ring_buffer_t *rb);
void rb_set_overwrite(ring_buffer_t *rb, bool enable);

/* Basic operations */
rb_err_t rb_put(ring_buffer_t *rb, const void *data);
rb_err_t rb_get(ring_buffer_t *rb, void *data);
rb_err_t rb_peek(const ring_buffer_t *rb, void *data);

/* Bulk operations (efficient) */
rb_size_t rb_put_multiple(ring_buffer_t *rb, const void *data, rb_size_t count);
rb_size_t rb_get_multiple(ring_buffer_t *rb, void *data, rb_size_t count);

/* State queries */
rb_size_t rb_used(const ring_buffer_t *rb);
rb_size_t rb_available(const ring_buffer_t *rb);
bool rb_is_empty(const ring_buffer_t *rb);
bool rb_is_full(const ring_buffer_t *rb);
rb_size_t rb_capacity(const ring_buffer_t *rb);
rb_size_t rb_skip(ring_buffer_t *rb, rb_size_t count);

/* Zero-copy DMA/advanced operations */
rb_size_t rb_get_write_ptr(ring_buffer_t *rb, void **ptr);
void rb_advance_head(ring_buffer_t *rb, rb_size_t count);
rb_size_t rb_get_read_ptr(ring_buffer_t *rb, void **ptr);
void rb_advance_tail(ring_buffer_t *rb, rb_size_t count);

/* Convenience macros */
#define rb_init_static_array(rb, arr) \
    rb_init((rb), (arr), sizeof(arr)/sizeof((arr)[0]), sizeof((arr)[0]))

#ifdef __cplusplus
}
#endif

#endif /* RING_BUFFER_H */
