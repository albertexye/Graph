#pragma once

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

/// gsize_t is the integer type of the graph.
/// So it must be able to hold the number of arcs.
/// The smaller the size is, the better the performance.
typedef uint8_t gsize_t;

#define GSIZE_SCN SCNu8

/// esize_t is the integer type of robber state.
/// So it must be able to hold max_degree^l.
/// The smaller the size is, the better the performance.
typedef uint8_t esize_t;

/// ssize_t is the integer type for indexing the state space.
/// So it must be able to hold n^(k + l).
/// The smaller the size is, the better the performance.
typedef uint32_t ssize_t;

constexpr size_t THREAD_COUNT = 10;
static_assert(THREAD_COUNT != 0);

constexpr gsize_t K = 5;
constexpr gsize_t L = 1;
static_assert(L > 0 && K >= L);
