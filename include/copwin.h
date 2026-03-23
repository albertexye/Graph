#pragma once

#include "arena.h"
#include "bitmap.h"
#include "graph.h"
#include "queue.h"
#include "result.h"

typedef struct CopwinContext
{
    Graph inverted;
    BitMap cop_state;
    esize_t* robber_state;
    Queue queue;

    const ssize_t* index_vector;
    ssize_t c_states, r_states, state_size, capture_counter;
} CopwinContext;

[[nodiscard]] CopwinContext
CopwinContext_new(Arena* perm_arena, Arena* temp_arena, const Graph* graph);

[[nodiscard]] Status CopwinContext_dump(const CopwinContext* context,
                                        FILE* file);

RESULT_DEFINE(CopwinContext) CopwinContextLoadResult;

[[nodiscard]] CopwinContextLoadResult CopwinContext_load(Arena* arena,
                                                         FILE* file);

[[nodiscard]] bool Graph_isCopwin(CopwinContext* context);
