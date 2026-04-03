#pragma once

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @typedef gsize_t
 * @brief The integer type of the graph.
 *
 * It must be able to hold the number of arcs.
 * The smaller the size is, the better the performance.
 */
typedef uint8_t gsize_t;

#define GSIZE_SCN SCNu8

/**
 * @typedef esize_t
 * @brief The integer type of robber state.
 *
 * It must be able to hold max_degree^l.
 * The smaller the size is, the better the performance.
 */
typedef uint8_t esize_t;

/**
 * @typedef ssize_t
 * @brief The integer type for indexing the state space.
 *
 * It must be able to hold n^(k + l).
 * The smaller the size is, the better the performance.
 */
typedef uint32_t ssize_t;

/**
 * @brief The number of threads to use for parallel processing.
 */
#define THREAD_COUNT 10
static_assert(THREAD_COUNT > 0);

/**
 * @brief Whether to show the progress.
 */
#define SHOW_PROGRESS 1
/**
 * @brief Whether to save the progress.
 */
#define SAVE_PROGRESS 0
/**
 * @brief The path of the file to save the progress.
 */
#define PROGRESS_FILE "progress.pgs"

/**
 * @brief The size of the permenant arena.
 */
constexpr size_t PERM_ARENA_SIZE = (size_t)8 * 1024;
/**
 * @brief The size of the temporary arena.
 */
constexpr size_t TEMP_ARENA_SIZE = (size_t)12 * 1024 * 1024 * 1024;
