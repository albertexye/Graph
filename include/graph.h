#pragma once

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
 * @return Whether the operation is successful.
 */
GraphSaveStatus Graph_save(const Graph* graph, const char* file_path);

/**
 * @brief Generates a random strongly connected graph by generating a cycle and
 * adding edges randomly.
 *
 * @param perm_arena The permanant arena allocator.
 * @param temp_arena The temporary arena allocator.
 * @param n The number of vertices.
 * @param p The probability to form an edge between two vertices.
 * @return The generated graph.
 */
Graph Graph_random(Arena* perm_arena, Arena* temp_arena, gsize_t n, double p);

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
 * @param arena The arena allocator.
 * @param dst_path The output binary file path.
 * @param src_path The input text file path.
 * @return Whether the compilation is successful.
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

/**
 * @brief Counts the number of arcs in the graph.
 *
 * @param graph The graph.
 * @return The number of arcs in the graph.
 */
gsize_t Graph_countArcs(const Graph* graph);

/**
 * @brief Calculates the density of the graph. actual_arc_count / max_arc_count.
 *
 * @param graph The graph.
 * @return The density between 0 and 1.
 */
double Graph_calcDensity(const Graph* graph);

/**
 * @brief Inverts the graph to reverse the direction of each arc.
 *
 * @param graph The graph to invert.
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @return The inverted new graph.
 */
Graph Graph_invert(const Graph* graph, Arena* perm_arena, Arena* temp_arena);

/**
 * @brief Calculates the RAM usage of the graph.
 *
 * @param graph The graph.
 * @return The RAM usage in bytes.
 */
size_t Graph_getRamSize(const Graph* graph);
