#pragma once

#include <stdio.h>

#include "arena.h"
#include "array.h"
#include "result.h"

/**
 * @class Graph
 * @brief A graph represented as a list of neighbor lists.
 * It represents a digraph that's not necessarily reflective.
 */
typedef struct Graph
{
    Array* vertices;
    gsize_t vertex_count;
} Graph;

typedef struct GraphInfo
{
    gsize_t vertex_count;
    gsize_t arc_count;
    double density;
    double average_degree;
    size_t ram_usage;
    size_t disk_usage;
    bool reflexive;
} GraphInfo;

RESULT_DEFINE(Graph) GraphLoadResult;

/**
 * @brief Loads a graph from file.
 *
 * @param arena The arena allocator.
 * @param file_path The file path of the graph file.
 * @return The loaded graph.
 */
[[nodiscard]] GraphLoadResult Graph_load(Arena* arena, FILE* file);

/**
 * @brief Saves a graph to a file.
 *
 * @param graph The graph to save.
 * @param file_path The file path to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status Graph_dump(const Graph* graph, FILE* file);

/**
 * @brief Makes a deep copy of the original graph.
 *
 * @param arena The arena allocator.
 * @param original The original graph.
 * @return The deep-copied graph.
 */
[[nodiscard]] Graph Graph_copy(Arena* arena, const Graph* original);

RESULT_DEFINE(Graph) GraphCompileResult;

/**
 * @brief Compiles a text graph to its binary representation.
 *
 * @param arena The arena allocator.
 * @param dst_path The output binary file path.
 * @param src_path The input text file path.
 * @return Whether the compilation is successful.
 */
[[nodiscard]] GraphCompileResult
Graph_compile(Arena* perm_arena, Arena* temp_arena, FILE* src_file);

/**
 * @brief Saves a graph to a file in a text format.
 *
 * @param graph The graph to decompile.
 * @param dst_file The file to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status Graph_decompile(const Graph* graph, FILE* dst_file);

/**
 * @brief Gets the information of a graph.
 *
 * @param graph The graph to get info from.
 * @return The graph info.
 */
[[nodiscard]] GraphInfo Graph_getInfo(const Graph* graph);

/**
 * @brief Inverts the graph to reverse the direction of each arc.
 *
 * @param graph The graph to invert.
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @return The inverted new graph.
 */
[[nodiscard]] Graph Graph_invert(const Graph* graph, Arena* perm_arena,
                                 Arena* temp_arena);

/**
 * @brief Finds the girth of an undirected connected graph.
 *
 * @param graph The graph to find the girth of.
 * @param arena The arena allocator.
 * @return The girth of the graph, or 0 if it has no cycles.
 */
[[nodiscard]] gsize_t Graph_girth(const Graph* graph, Arena* arena);
