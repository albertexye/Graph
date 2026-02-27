#pragma once

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Byte alignment of allocated memory.
 * This helps improve performance when fetching integers from memory.
 * Must be a power of 2.
 *
 * In this case, a 32-byte alignment allows potential AVX2 optimizations.
 * Larger alignments can waste more memory, but the loss is marginal.
 */
constexpr size_t ARENA_ALIGNMENT = 32;

/**
 * @brief The initial size of the arena allocator.
 */
constexpr size_t ARENA_INITIAL_SIZE = 16;

/**
 * @brief The growth factor of the arena allocator when it runs out of memory.
 */
constexpr size_t ARENA_GROWTH_FACTOR = 2;

/**
 * @brief Whether arrays check bounds.
 *
 * Performance impact: medium
 */
#define ARRAY_BOUNDS_CHECKING false

/**
 * @brief Whether bitmaps check bounds.
 *
 * Performance impact: high
 */
#define BITMAP_BOUNDS_CHECKING false

/**
 * @brief Whether lists check bounds.
 *
 * Performance impact: medium
 */
#define LIST_BOUNDS_CHECKING false

/**
 * @brief Whether binary search is used in neighbor removal.
 */
#define ENABLE_BINARY_SEARCH false

/// gsize_t is the integer type of the graph.
/// So it must be able to hold the number of vertices.
/// The smaller the size is, the better the performance.
typedef uint32_t gsize_t;

#define GSIZE_MAX UINT32_MAX

#define GSIZE_PRINT PRIu32
