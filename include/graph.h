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
    GsizeArray* vertices;
    size_t vertex_count;
} Graph;

typedef struct GraphInfo
{
    gsize_t vertex_count;
    gsize_t arc_count;
    double density;
    double average_degree;
    size_t ram_usage;
    size_t disk_usage;
} GraphInfo;

RESULT_DEFINE(Graph) GraphLoadResult;

/**
 * @brief Loads a graph from file.
 *
 * @param arena The arena allocator.
 * @param file_path The file path of the graph file.
 * @return The loaded graph.
 */
[[nodiscard]] GraphLoadResult Graph_load(Arena* arena, const char* file_path);

/**
 * @brief Saves a graph to a file.
 *
 * @param graph The graph to save.
 * @param file_path The file path to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status Graph_save(const Graph* graph, const char* file_path);

RESULT_DEFINE(Graph) GraphRandomResult;

/**
 * @brief Generates a random strongly connected graph by generating a cycle and
 * adding arcs randomly. The probability of forming an arc between any two
 * vertices is p after the initial circular connection.
 *
 * @param perm_arena The permanant arena allocator.
 * @param temp_arena The temporary arena allocator.
 * @param n The number of vertices.
 * @param p The probability an arc will form.
 * @return The generated graph.
 */
[[nodiscard]] GraphRandomResult
Graph_randomWithP(Arena* perm_arena, Arena* temp_arena, gsize_t n, double p);

/**
 * @brief Generates a random strongly connected graph by generating a cycle and
 * adding arcs randomly. The probability of forming an arc is determined by
 * the target density.
 *
 * @param perm_arena The permanant arena allocator.
 * @param temp_arena The temporary arena allocator.
 * @param n The number of vertices.
 * @param density The target density.
 * @return The generated graph.
 */
[[nodiscard]] GraphRandomResult Graph_randomWithDensity(Arena* perm_arena,
                                                        Arena* temp_arena,
                                                        gsize_t n,
                                                        double density);

/**
 * @brief Generates a random strongly connected graph by generating a cycle and
 * adding arcs randomly. The probability of forming an arc is determined by
 * the target degree.
 *
 * @param perm_arena The permanant arena allocator.
 * @param temp_arena The temporary arena allocator.
 * @param n The number of vertices.
 * @param degree The target degree.
 * @return The generated graph.
 */
[[nodiscard]] GraphRandomResult Graph_randomWithDegree(Arena* perm_arena,
                                                       Arena* temp_arena,
                                                       gsize_t n,
                                                       double degree);

/**
 * @brief Makes a deep copy of the original graph.
 *
 * @param arena The arena allocator.
 * @param original The original graph.
 * @return The deep-copied graph.
 */
Graph Graph_copy(Arena* arena, const Graph* original);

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
Graph_compile(Arena* perm_arena, Arena* temp_arena, const char* src_path);

[[nodiscard]] Status Graph_decompile(const Graph* graph, const char* dst_path);

/**
 * @brief Checks if the graph is cop-win. Will modify the graph.
 *
 * @param graph The graph to check.
 * @param arena The arena allocator.
 * @return true if the graph is cop-win; false otherwise.
 */
bool Graph_isCopwin(const Graph* graph, Arena* perm_arena, Arena* temp_arena);

GraphInfo Graph_getInfo(const Graph* graph);

/**
 * @brief Inverts the graph to reverse the direction of each arc.
 *
 * @param graph The graph to invert.
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @return The inverted new graph.
 */
Graph Graph_invert(const Graph* graph, Arena* perm_arena, Arena* temp_arena);
