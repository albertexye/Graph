#pragma once

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief The initial size of the arena allocator in bytes.
 */
constexpr size_t ARENA_INITIAL_SIZE = 1 * 1024 * 1024;

/**
 * @brief The growth factor of the arena allocator when it runs out of memory.
 */
constexpr size_t ARENA_GROWTH_FACTOR = 2;

/**
 * @brief The maximum growth the arena allocator can make when it runs out of
 * memory, in bytes.
 */
constexpr size_t ARENA_GROWTH_CAP = 64 * 1024 * 1024;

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
