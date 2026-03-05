#pragma once

#include "arena.h"
#include "config.h"
#include "graph.h"

bool Graph_isCopwin(const Graph* graph, Arena* perm_arena, Arena* temp_arena,
                    gsize_t k, gsize_t l);
