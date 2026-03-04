#pragma once

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

/// gsize_t is the integer type of the graph.
/// So it must be able to hold the number of arcs.
/// The smaller the size is, the better the performance.
typedef uint16_t gsize_t;

#define GSIZE_MAX UINT32_MAX

#define GSIZE_PRINT PRIu32

/// UINT32_MAX is 4,294,967,295
#define GSIZE_MAX_DECIMAL_LEN 10

/// esize_t is the integer type of arc count.
/// So it must be able to hold the number of arcs from any single vertex.
/// The smaller the size is, the better the performance.
typedef uint8_t esize_t;

#define ESIZE_MAX UINT8_MAX
