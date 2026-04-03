#pragma once

#include "arena.h"
#include "config.h"

/**
 * @brief Checks if i-graphs are k-cop-win against l robbers.
 *
 * It iterates through all i-graphs with vertex count in range [n_min, n_max],
 * and prints whether each graph is k-cop-win.
 *
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @param n_min The minimum vertex count.
 * @param n_max The maximum vertex count.
 */
void check_i_graphs_run(Arena* perm_arena, Arena* temp_arena, gsize_t n_min,
                        gsize_t n_max);
