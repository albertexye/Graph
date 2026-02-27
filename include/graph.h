#pragma once

#include "arena.h"
#include "array.h"
#include "result.h"

/**
 * @class Graph
 * @brief A graph represented as a list of neighbor lists.
 */
typedef struct Graph
{
    Array* vertices;
    size_t vertex_count;
} Graph;

RESULT_DEFINE(Graph) GraphLoadResult;

/**
 * @brief Loads a graph from file.
 *
 * @param arena The arena allocator.
 * @param file_path The file path of the graph file.
 * @return The loaded graph.
 */
GraphLoadResult Graph_load(Arena* arena, const char* file_path);

STATUS_DEFINE GraphSaveStatus;

/**
 * @brief Saves a graph to a file.
 *
 * @param graph The graph to save.
 * @param file_path The file path to write to.
 * @return true if the operation is successful; false otherwise.
 */
GraphSaveStatus Graph_save(const Graph* graph, const char* file_path);

/**
 * @brief Makes a deep copy of the original graph.
 *
 * @param arena The arena allocator.
 * @param original The original graph.
 * @return The deep-copied graph.
 */
Graph Graph_copy(Arena* arena, const Graph* original);

STATUS_DEFINE GraphCompileStatus;

/**
 * @brief Compiles a text graph to its binary representation.
 *
 * @param dst_path The output binary file path.
 * @param src_path The input text file path.
 * @return true if the compilation is successful; false otherwise.
 */
GraphCompileStatus Graph_compile(Arena* arena, const char* dst_path,
                                 const char* src_path);

/**
 * @brief Checks if the graph is cop-win. Will modify the graph.
 *
 * @param graph The graph to check.
 * @param arena The arena allocator.
 * @return true if the graph is cop-win; false otherwise.
 */
bool Graph_isCopwin(Graph* graph, Arena* arena);
