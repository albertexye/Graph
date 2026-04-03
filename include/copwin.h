#pragma once

#include "arena.h"
#include "bitmap.h"
#include "graph.h"
#include "queue.h"
#include "result.h"

/**
 * @struct CopwinContext
 * @brief Context for the k-cop-win vs l-robbers check.
 */
typedef struct CopwinContext
{
    gsize_t k, l;
    Graph inverted;
    BitMap cop_state;
    esize_t* robber_state;
    Queue queue;

    const ssize_t* index_vector;
    ssize_t c_states, r_states, state_size, capture_counter;
} CopwinContext;

/**
 * @brief Creates a new CopwinContext.
 *
 * @param arena The arena allocator.
 * @param k The number of cops.
 * @param l The number of robbers.
 * @param graph The graph to check.
 * @return The created CopwinContext.
 */
[[nodiscard]] CopwinContext CopwinContext_new(Arena* arena, const gsize_t k,
                                              const gsize_t l,
                                              const Graph* graph);

/**
 * @brief Saves a CopwinContext to a file.
 *
 * @param context The context to save.
 * @param file The file to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status CopwinContext_dump(const CopwinContext* context,
                                        FILE* file);

RESULT_DEFINE(CopwinContext) CopwinContextLoadResult;

/**
 * @brief Loads a CopwinContext from a file.
 *
 * @param arena The arena allocator.
 * @param file The file to read from.
 * @return The loaded CopwinContext or an error.
 */
[[nodiscard]] CopwinContextLoadResult CopwinContext_load(Arena* arena,
                                                         FILE* file);

/**
 * @brief Checks if a graph is k-cop-win against l robbers.
 *
 * @param context The context for the check.
 * @return Whether the graph is k-cop-win.
 */
[[nodiscard]] bool Graph_isCopwin(CopwinContext* context);
