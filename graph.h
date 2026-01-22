#pragma once

#include "arena.h"
#include "array.h"

typedef struct Graph
{
    Array* nodes;
    size_t size;
} Graph;

Graph Graph_load(Arena* arena, const char* file_path);

bool Graph_save(const Graph* graph, const char* file_path);
