#pragma once

#include <stdint.h>

/// gsize_t is the integer type of the graph.
/// So it must be able to hold the number of arcs.
/// The smaller the size is, the better the performance.
typedef uint16_t gsize_t;
