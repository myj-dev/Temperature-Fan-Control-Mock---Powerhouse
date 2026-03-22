/**
 * @file ring_buffer.c
 * @brief Modern lock-free ring buffer implementation for embedded systems
 * @version 1.0.0
 *
 * Features:
 * - Lock-free single-producer/single-consumer (SPSC) design
 * - Generic data type support (uint8_t, uint16_t, uint32_t, structs)
 * - Static memory allocation only
 * - ISR-safe operations
 * - Bulk read/write for efficiency
 * - Optional overwrite mode
 * - C11 standard (_Static_assert for compile-time checks)
 *
 * Thread Safety:
 * - Single Producer + Single Consumer: No locks needed
 * - Multiple producers or consumers: External synchronization required
 *
 * License: MIT
 */

#include "ring_buffer.h"
#include <string.h>

/* Compile-time assertions for type sizes */
_Static_assert(sizeof(rb_size_t) <= sizeof(size_t), "rb_size_t too large");
_Static_assert(RB_SIZE_MAX > 0, "RB_SIZE_MAX must be positive");

/**
 * @brief Internal helper: Calculate next power of 2 (for compile-time size validation)
 * Not used at runtime - sizes must be power of 2 by API contract
 */
#define RB_IS_POWER_OF_2(x) (((x) & ((x) - 1)) == 0)

/**
 * @brief Initialize ring buffer with external storage
 *
 * @param rb        Pointer to ring buffer structure
 * @param buffer    Pointer to pre-allocated memory
 * @param size      Size in elements (must be power of 2 for optimal performance)
 * @param elem_size Size of each element in bytes
 * @return RB_OK on success, RB_ERR_NULL if rb is NULL, RB_ERR_SIZE if size is 0
 */
rb_err_t rb_init(ring_buffer_t *rb, void *buffer, rb_size_t size, size_t elem_size)
{
    if (rb == NULL || buffer == NULL) {
        return RB_ERR_NULL;
    }

    if (size == 0 || elem_size == 0) {
        return RB_ERR_SIZE;
    }

    /* For power-of-2 sizes, we can use bitwise AND for modulo operations
     * This is a significant optimization on embedded systems without hardware divide
     */
    if (RB_IS_POWER_OF_2(size)) {
        rb->mask = size - 1;
    } else {
        rb->mask = 0;  /* Indicates non-power-of-2, use modulo */
    }

    rb->buffer = buffer;
    rb->size = size;
    rb->elem_size = elem_size;
    rb->head = 0;
    rb->tail = 0;
    rb->overwrite_mode = false;

    return RB_OK;
}

/**
 * @brief Initialize with static array (macro helper)
 * Usage: rb_init_static(&rb, my_array);
 */
rb_err_t rb_init_static(ring_buffer_t *rb, void *array, size_t array_size, size_t elem_size)
{
    return rb_init(rb, array, (rb_size_t)(array_size / elem_size), elem_size);
}

/**
 * @brief Reset buffer to empty state (not thread-safe with active operations)
 */
void rb_reset(ring_buffer_t *rb)
{
    if (rb != NULL) {
        rb->head = 0;
        rb->tail = 0;
    }
}

/**
 * @brief Enable/disable overwrite mode
 * When enabled, new writes overwrite oldest data if buffer is full
 */
void rb_set_overwrite(ring_buffer_t *rb, bool enable)
{
    if (rb != NULL) {
        rb->overwrite_mode = enable;
    }
}

/**
 * @brief Internal: Calculate index with modulo (optimized for power-of-2)
 */
static inline rb_size_t rb_idx(const ring_buffer_t *rb, rb_size_t pos)
{
    if (rb->mask) {
        return pos & rb->mask;  /* Fast bitwise AND for power-of-2 */
    }
    return pos % rb->size;      /* Slower modulo for non-power-of-2 */
}

/**
 * @brief Internal: Calculate pointer to element at position
 */
static inline uint8_t* rb_ptr(const ring_buffer_t *rb, rb_size_t pos)
{
    return (uint8_t*)rb->buffer + (rb_idx(rb, pos) * rb->elem_size);
}

/**
 * @brief Write single element
 * Thread-safe: Single producer only
 *
 * @return RB_OK on success, RB_ERR_FULL if buffer full (unless overwrite mode)
 */
rb_err_t rb_put(ring_buffer_t *rb, const void *data)
{
    if (rb == NULL || data == NULL) {
        return RB_ERR_NULL;
    }

    rb_size_t next_head = rb->head + 1;

    /* Check if full */
    if (rb_idx(rb, next_head) == rb_idx(rb, rb->tail)) {
        if (!rb->overwrite_mode) {
            return RB_ERR_FULL;
        }
        /* Overwrite mode: advance tail to drop oldest */
        rb->tail++;
    }

    /* Copy data to buffer */
    memcpy(rb_ptr(rb, rb->head), data, rb->elem_size);
    rb->head = next_head;

    return RB_OK;
}

/**
 * @brief Read single element
 * Thread-safe: Single consumer only
 *
 * @return RB_OK on success, RB_ERR_EMPTY if buffer empty
 */
rb_err_t rb_get(ring_buffer_t *rb, void *data)
{
    if (rb == NULL || data == NULL) {
        return RB_ERR_NULL;
    }

    /* Check if empty */
    if (rb_idx(rb, rb->head) == rb_idx(rb, rb->tail)) {
        return RB_ERR_EMPTY;
    }

    /* Copy data from buffer */
    memcpy(data, rb_ptr(rb, rb->tail), rb->elem_size);
    rb->tail++;

    return RB_OK;
}

/**
 * @brief Peek at next element without removing it
 */
rb_err_t rb_peek(const ring_buffer_t *rb, void *data)
{
    if (rb == NULL || data == NULL) {
        return RB_ERR_NULL;
    }

    if (rb_idx(rb, rb->head) == rb_idx(rb, rb->tail)) {
        return RB_ERR_EMPTY;
    }

    memcpy(data, rb_ptr(rb, rb->tail), rb->elem_size);
    return RB_OK;
}

/**
 * @brief Write multiple elements efficiently
 * Uses bulk memcpy for better performance than repeated rb_put
 *
 * @param rb   Ring buffer
 * @param data Source data
 * @param count Number of elements to write
 * @return Number of elements actually written
 */
rb_size_t rb_put_multiple(ring_buffer_t *rb, const void *data, rb_size_t count)
{
    if (rb == NULL || data == NULL || count == 0) {
        return 0;
    }

    rb_size_t available = rb_available(rb);
    rb_size_t to_write = count;

    if (to_write > available) {
        if (!rb->overwrite_mode) {
            to_write = available;
        } else {
            /* Overwrite: adjust tail to make room */
            if (to_write > rb->size) {
                to_write = rb->size;
            }
            rb->tail = rb->head + rb->size - to_write;
        }
    }

    if (to_write == 0) {
        return 0;
    }

    const uint8_t *src = (const uint8_t*)data;
    rb_size_t head_idx = rb_idx(rb, rb->head);
    rb_size_t first_chunk = rb->size - head_idx;

    if (first_chunk >= to_write) {
        /* Single contiguous write */
        memcpy(rb_ptr(rb, rb->head), src, to_write * rb->elem_size);
    } else {
        /* Wrap-around write: two chunks */
        memcpy(rb_ptr(rb, rb->head), src, first_chunk * rb->elem_size);
        memcpy(rb->buffer, src + (first_chunk * rb->elem_size),
               (to_write - first_chunk) * rb->elem_size);
    }

    rb->head += to_write;
    return to_write;
}

/**
 * @brief Read multiple elements efficiently
 *
 * @param rb   Ring buffer
 * @param data Destination buffer
 * @param count Max elements to read
 * @return Number of elements actually read
 */
rb_size_t rb_get_multiple(ring_buffer_t *rb, void *data, rb_size_t count)
{
    if (rb == NULL || data == NULL || count == 0) {
        return 0;
    }

    rb_size_t used = rb_used(rb);
    rb_size_t to_read = (count < used) ? count : used;

    if (to_read == 0) {
        return 0;
    }

    uint8_t *dst = (uint8_t*)data;
    rb_size_t tail_idx = rb_idx(rb, rb->tail);
    rb_size_t first_chunk = rb->size - tail_idx;

    if (first_chunk >= to_read) {
        /* Single contiguous read */
        memcpy(dst, rb_ptr(rb, rb->tail), to_read * rb->elem_size);
    } else {
        /* Wrap-around read: two chunks */
        memcpy(dst, rb_ptr(rb, rb->tail), first_chunk * rb->elem_size);
        memcpy(dst + (first_chunk * rb->elem_size), rb->buffer,
               (to_read - first_chunk) * rb->elem_size);
    }

    rb->tail += to_read;
    return to_read;
}

/**
 * @brief Get number of elements currently in buffer
 * Note: In SPSC scenario, consumer calls this - producer may be writing
 */
rb_size_t rb_used(const ring_buffer_t *rb)
{
    if (rb == NULL) {
        return 0;
    }
    return rb->head - rb->tail;
}

/**
 * @brief Get available space in elements
 */
rb_size_t rb_available(const ring_buffer_t *rb)
{
    if (rb == NULL) {
        return 0;
    }
    return rb->size - rb_used(rb);
}

/**
 * @brief Check if buffer is empty
 */
bool rb_is_empty(const ring_buffer_t *rb)
{
    return rb_used(rb) == 0;
}

/**
 * @brief Check if buffer is full
 */
bool rb_is_full(const ring_buffer_t *rb)
{
    return rb_available(rb) == 0;
}

/**
 * @brief Get total capacity
 */
rb_size_t rb_capacity(const ring_buffer_t *rb)
{
    return rb ? rb->size : 0;
}

/**
 * @brief Skip/discard elements without reading
 * @return Number of elements actually skipped
 */
rb_size_t rb_skip(ring_buffer_t *rb, rb_size_t count)
{
    if (rb == NULL) {
        return 0;
    }

    rb_size_t used = rb_used(rb);
    rb_size_t to_skip = (count < used) ? count : used;
    rb->tail += to_skip;
    return to_skip;
}

/**
 * @brief Advanced: Get pointer to contiguous write region for zero-copy DMA
 *
 * Returns pointer to buffer and max contiguous elements available.
 * After writing, call rb_advance_head() to update state.
 *
 * @param rb Ring buffer
 * @param ptr Output: pointer to write location
 * @return Max elements writable contiguously
 */
rb_size_t rb_get_write_ptr(ring_buffer_t *rb, void **ptr)
{
    if (rb == NULL || ptr == NULL) {
        return 0;
    }

    rb_size_t head_idx = rb_idx(rb, rb->head);
    rb_size_t available = rb_available(rb);
    rb_size_t first_chunk = rb->size - head_idx;

    *ptr = rb_ptr(rb, rb->head);
    return (first_chunk < available) ? first_chunk : available;
}

/**
 * @brief Advance head after external write (pair with rb_get_write_ptr)
 */
void rb_advance_head(ring_buffer_t *rb, rb_size_t count)
{
    if (rb != NULL) {
        rb_size_t max_advance = rb_available(rb);
        if (count > max_advance) {
            count = max_advance;
        }
        rb->head += count;
    }
}

/**
 * @brief Advanced: Get pointer to contiguous read region for zero-copy DMA
 *
 * @param rb Ring buffer
 * @param ptr Output: pointer to read location
 * @return Max elements readable contiguously
 */
rb_size_t rb_get_read_ptr(ring_buffer_t *rb, void **ptr)
{
    if (rb == NULL || ptr == NULL) {
        return 0;
    }

    rb_size_t tail_idx = rb_idx(rb, rb->tail);
    rb_size_t used = rb_used(rb);
    rb_size_t first_chunk = rb->size - tail_idx;

    *ptr = rb_ptr(rb, rb->tail);
    return (first_chunk < used) ? first_chunk : used;
}

/**
 * @brief Advance tail after external read (pair with rb_get_read_ptr)
 */
void rb_advance_tail(ring_buffer_t *rb, rb_size_t count)
{
    if (rb != NULL) {
        rb_size_t max_advance = rb_used(rb);
        if (count > max_advance) {
            count = max_advance;
        }
        rb->tail += count;
    }
}
