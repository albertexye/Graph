#pragma once

#include "graph.h"

/**
 * @brief Generates an i-graph.
 *
 * An i-graph is a graph where each vertex is a subset of size i of {1, ..., n}.
 * Two vertices are adjacent if the size of their intersection is i - 1.
 *
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @param n The size of the set.
 * @param k The number of cops.
 * @param l The number of robbers.
 * @return The generated graph.
 */
Graph generate_i_graph(Arena* perm_arena, Arena* temp_arena, gsize_t n,
                       gsize_t k, gsize_t l);
