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
 * @brief The size of the arena allocator.
 *
 * The program will crash if the size is too small.
 */
constexpr size_t ARENA_SIZE = 1 * 1024 * 1024;

/**
 * @brief Whether the arena allocator checks bounds when allocating.
 *
 * Performance impact: low
 */
#define ARENA_BOUNDS_CHECKING true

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
