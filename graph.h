#pragma once

#include "arena.h"
#include "array.h"

/**
 * @class Graph
 * @brief A graph represented as a list of neighbor lists.
 */
typedef struct Graph
{
    Array* vertices;
    size_t vertex_count;
} Graph;

/**
 * @brief Loads a graph from file.
 *
 * @param arena The arena allocator.
 * @param file_path The file path of the graph file.
 * @return The loaded graph.
 */
Graph Graph_load(Arena* arena, const char* file_path);

/**
 * @brief Saves a graph to a file.
 *
 * @param graph The graph to save.
 * @param file_path The file path to write to.
 * @return true if the operation is successful; false otherwise.
 */
bool Graph_save(const Graph* graph, const char* file_path);
