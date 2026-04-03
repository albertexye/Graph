#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "array.h"
#include "bitmap.h"
#include "config.h"
#include "file.h"
#include "graph.h"
#include "list.h"
#include "result.h"

static constexpr size_t GSIZE_MAX = (1ULL << (sizeof(gsize_t) * 8)) - 1;

GraphLoadResult Graph_load(Arena* const arena, FILE* const file)
{
    gsize_t vertex_count;
    FREAD(file, vertex_count, file_error);
    Array* const vertices = ARENA_ALLOC(arena, Array, vertex_count);
    for (size_t i = 0; i < vertex_count; ++i)
    {
        const auto result = Array_load(arena, file);
        if (!result.success)
        {
            return (GraphLoadResult)RESULT_CONVERT(result);
        }
        const Array vertex = result.value.data;
        if (vertex.size > vertex_count || vertex.size == 0)
        {
            goto format_error;
        }
        vertices[i] = vertex;
        for (size_t j = 0; j < vertex.size; ++j)
        {
            if (vertex.data[j] >= vertex_count)
            {
                goto format_error;
            }
        }
    }
    const Graph graph = {.vertices = vertices, .vertex_count = vertex_count};
    return (GraphLoadResult)RESULT_OK(graph);
file_error:
    return (GraphLoadResult)RESULT_ERROR("failed to load graph from file");
format_error:
    return (GraphLoadResult)RESULT_ERROR("invalid graph format");
}

Status Graph_dump(const Graph* const graph, FILE* const file)
{
    FWRITE(file, graph->vertex_count, file_error);
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const auto status = Array_dump(graph->vertices + i, file);
        if (!status.success)
        {
            return status;
        }
    }
    return STATUS_OK;
file_error:
    return STATUS_ERROR("failed to write to graph file");
}

Graph Graph_copy(Arena* const arena, const Graph* const original)
{
    Graph graph = {.vertices =
                       ARENA_ALLOC(arena, Array, original->vertex_count),
                   .vertex_count = original->vertex_count};
    for (gsize_t i = 0; i < original->vertex_count; ++i)
    {
        Array vertex = Array_new(arena, original->vertices[i].size);
        memcpy(vertex.data, original->vertices[i].data,
               sizeof(original->vertices[i].data[0]) *
                   original->vertices[i].size);
    }
    return graph;
}

RESULT_DEFINE(gsize_t) GraphReadNumberResult;

/**
 * @brief Reads a non-negative integer from a text file, consuming the next
 * non-digit character.
 *
 * @param file The file to read from.
 * @param number The output number.
 * @return true if read successfully, false otherwise.
 */
[[nodiscard]] static GraphReadNumberResult Graph_readNumber(FILE* const file)
{
    int c;
    gsize_t number = 0;
    int digit_count = 0;
    while ((c = fgetc(file)) != EOF)
    {
        if (c < '0' || c > '9')
        {
            break;
        }
        if (number > GSIZE_MAX / 10)
        {
            return (GraphReadNumberResult)RESULT_ERROR("integer overflow");
        }
        number *= 10;
        const gsize_t digit = c - '0';
        if (number > GSIZE_MAX - digit)
        {
            return (GraphReadNumberResult)RESULT_ERROR("integer overflow");
        }
        number += digit;
        ++digit_count;
    }
    if (ferror(file))
    {
        return (GraphReadNumberResult)RESULT_ERROR("failed to read file");
    }
    if (digit_count == 0)
    {
        return (GraphReadNumberResult)RESULT_ERROR("no digit found");
    }
    return (GraphReadNumberResult)RESULT_OK(number);
}

RESULT_DEFINE(List) CountVerticesResult;

/**
 * @brief Counts the number of vertices and the length of each vertex in a graph
 * text file.
 *
 * @param arena The arena allocator.
 * @param file The file stream.
 * @return A list of the lengths of each vertex in order.
 */
[[nodiscard]] static CountVerticesResult Graph_countVertices(Arena* const arena,
                                                             FILE* const file)
{
    List vertex_sizes = List_new(arena, 64);
    char c;
    gsize_t vertex_size = 1;
    while ((c = fgetc(file)) != EOF)
    {
        if (c == ',')
        {
            if (vertex_size == GSIZE_MAX)
            {
                return (CountVerticesResult)RESULT_ERROR(
                    "neighbor count integer overflow");
            }
            ++vertex_size;
        }
        else if (c == '\n')
        {
            List_add(&vertex_sizes, arena, vertex_size);
            vertex_size = 1;
        }
        else if (c < '0' || c > '9')
        {
            return (CountVerticesResult)RESULT_ERROR(
                "invalid character in graph text file");
        }
    }
    List_add(&vertex_sizes, arena, vertex_size);
    return (CountVerticesResult)RESULT_OK(vertex_sizes);
}

GraphCompileResult Graph_compile(Arena* const perm_arena,
                                 Arena* const temp_arena, FILE* const src_file)
{
    const auto count_vertices_result =
        Graph_countVertices(temp_arena, src_file);
    if (!count_vertices_result.success)
    {
        return (GraphCompileResult)RESULT_CONVERT(count_vertices_result);
    }
    const List vertex_sizes = count_vertices_result.value.data;
    if (fseek(src_file, 0, SEEK_SET))
    {
        return (GraphCompileResult)RESULT_ERROR("failed to read text file");
    }
    Graph graph = {
        .vertices = ARENA_ALLOC(perm_arena, Array, vertex_sizes.size),
        .vertex_count = vertex_sizes.size,
    };
    for (gsize_t i = 0; i < vertex_sizes.size; ++i)
    {
        const gsize_t vertex_size = vertex_sizes.data[i];
        Array vertex = Array_new(perm_arena, vertex_size);
        for (gsize_t j = 0; j < vertex_size; ++j)
        {
            const auto read_number_result = Graph_readNumber(src_file);
            if (!read_number_result.success)
            {
                return (GraphCompileResult)RESULT_CONVERT(read_number_result);
            }
            const gsize_t neighbor_index = read_number_result.value.data;
            if (neighbor_index >= graph.vertex_count)
            {
                return (GraphCompileResult)RESULT_ERROR(
                    "neighbor index out of range");
            }
            vertex.data[j] = neighbor_index;
        }
        graph.vertices[i] = vertex;
    }
    return (GraphCompileResult)RESULT_OK(graph);
}

/**
 * @brief Writes a number to a text file.
 *
 * @param file The file to write to.
 * @param number The number to write.
 * @return Whether the operation was successful.
 */
[[nodiscard]] static Status Graph_writeNumber(FILE* const file,
                                              const gsize_t number)
{
    if (number == 0)
    {
        if (fputc('0', file) == EOF)
        {
            return STATUS_ERROR("failed to write number");
        }
        return STATUS_OK;
    }
    char stack[20]; // Enough to hold UINT64_MAX
    size_t len = 0;
    gsize_t n = number;
    while (n)
    {
        const char c = n % 10 + '0';
        n /= 10;
        stack[len++] = c;
    }
    for (size_t i = 0; i < len; ++i)
    {
        if (fputc(stack[len - 1 - i], file) == EOF)
        {
            return STATUS_ERROR("failed to write number");
        }
    }
    return STATUS_OK;
}

Status Graph_decompile(const Graph* const graph, FILE* const dst_file)
{
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const Array vertex = graph->vertices[i];
        const auto status = Graph_writeNumber(dst_file, vertex.data[0]);
        if (!status.success)
        {
            return status;
        }
        for (size_t j = 1; j < vertex.size; ++j)
        {
            if (fputc(',', dst_file) == EOF)
            {
                return STATUS_ERROR("failed to write comma");
            }
            const auto status = Graph_writeNumber(dst_file, vertex.data[j]);
            if (!status.success)
            {
                return status;
            }
        }
        if (fputc('\n', dst_file) == EOF)
        {
            return STATUS_ERROR("failed to write new line");
        }
    }
    return STATUS_OK;
}

/**
 * @brief Counts the total number of arcs in a graph.
 *
 * @param graph The graph object.
 * @return The total number of arcs.
 */
[[nodiscard]] static gsize_t Graph_countArcs(const Graph* const graph)
{
    gsize_t count = 0;
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        count += graph->vertices[i].size;
    }
    return count;
}

/**
 * @brief Calculates the density of a graph.
 *
 * @param vertex_count The number of vertices.
 * @param arc_count The number of arcs.
 * @return The density.
 */
static double Graph_calcDensity(const gsize_t vertex_count,
                                const gsize_t arc_count)
{
    const double max_arc_count = (double)vertex_count * (double)vertex_count;
    return (double)arc_count / max_arc_count;
}

/**
 * @brief Calculates the average degree of a graph.
 *
 * @param vertex_count The number of vertices.
 * @param arc_count The number of arcs.
 * @return The average degree.
 */
static double Graph_calcAverageDegree(const gsize_t vertex_count,
                                      const gsize_t arc_count)
{
    return (double)arc_count / (double)vertex_count;
}

/**
 * @brief Estimates the RAM usage of a graph.
 *
 * @param vertex_count The number of vertices.
 * @param arc_count The number of arcs.
 * @return The estimated RAM usage in bytes.
 */
static size_t Graph_getRamUsage(const gsize_t vertex_count,
                                const gsize_t arc_count)
{
    return (size_t)vertex_count * sizeof(Array) +
           (size_t)arc_count * sizeof(gsize_t);
}

/**
 * @brief Estimates the disk usage of a graph.
 *
 * @param vertex_count The number of vertices.
 * @param arc_count The number of arcs.
 * @return The estimated disk usage in bytes.
 */
static size_t Graph_getDiskUsage(const gsize_t vertex_count,
                                 const gsize_t arc_count)
{
    return sizeof(gsize_t) + (size_t)vertex_count * sizeof(gsize_t) +
           (size_t)arc_count * sizeof(gsize_t);
}

/**
 * @brief Checks if a graph is reflexive.
 *
 * A graph is reflexive if every vertex has a self-loop.
 *
 * @param graph The graph object.
 * @return Whether the graph is reflexive.
 */
static bool Graph_isReflexive(const Graph* const graph)
{
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const Array vertex = graph->vertices[i];
        bool found = false;
        for (size_t j = 0; j < vertex.size; ++j)
        {
            if (vertex.data[j] == i)
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            return false;
        }
    }
    return true;
}

GraphInfo Graph_getInfo(const Graph* const graph)
{
    const gsize_t arc_count = Graph_countArcs(graph);
    const double density = Graph_calcDensity(graph->vertex_count, arc_count);
    const double average_degree =
        Graph_calcAverageDegree(graph->vertex_count, arc_count);
    const size_t ram_usage = Graph_getRamUsage(graph->vertex_count, arc_count);
    const size_t disk_usage =
        Graph_getDiskUsage(graph->vertex_count, arc_count);
    const bool is_reflexive = Graph_isReflexive(graph);
    return (GraphInfo){
        .vertex_count = graph->vertex_count,
        .arc_count = arc_count,
        .density = density,
        .average_degree = average_degree,
        .ram_usage = ram_usage,
        .disk_usage = disk_usage,
        .reflexive = is_reflexive,
    };
}

Graph Graph_invert(const Graph* const graph, Arena* const perm_arena,
                   Arena* const temp_arena)
{
    // Time complexity: O(n + m)
    // Space complexity: O(n + m)
    Array vertex_sizes = Array_new(temp_arena, graph->vertex_count);
    for (gsize_t i = 0; i < graph->vertex_count; ++i)
    {
        const Array original_vertex = graph->vertices[i];
        for (gsize_t j = 0; j < original_vertex.size; ++j)
        {
            const gsize_t neighbor_index = original_vertex.data[j];
            ++vertex_sizes.data[neighbor_index];
        }
    }
    Graph inverted = {
        .vertices = ARENA_ALLOC(perm_arena, Array, graph->vertex_count),
        .vertex_count = graph->vertex_count,
    };
    for (gsize_t i = 0; i < graph->vertex_count; ++i)
    {
        inverted.vertices[i] = Array_new(perm_arena, vertex_sizes.data[i]);
    }
    memset(vertex_sizes.data, 0,
           sizeof(vertex_sizes.data[0]) * vertex_sizes.size);
    for (gsize_t i = 0; i < graph->vertex_count; ++i)
    {
        const Array original_vertex = graph->vertices[i];
        for (gsize_t j = 0; j < original_vertex.size; ++j)
        {
            const gsize_t neighbor_index = original_vertex.data[j];
            inverted.vertices[neighbor_index]
                .data[vertex_sizes.data[neighbor_index]] = i;
            ++vertex_sizes.data[neighbor_index];
        }
    }
    return inverted;
}

gsize_t Graph_girth(const Graph* const graph, Arena* const arena)
{
    const gsize_t n = graph->vertex_count;
    if (n == 0)
    {
        return 0;
    }

    gsize_t* const dist = ARENA_ALLOC(arena, gsize_t, n);
    gsize_t* const parent = ARENA_ALLOC(arena, gsize_t, n);
    gsize_t* const queue = ARENA_ALLOC(arena, gsize_t, n);

    gsize_t min_girth = 0;

    for (gsize_t i = 0; i < n; ++i)
    {
        memset(dist, 255, sizeof(gsize_t) * n);
        memset(parent, 255, sizeof(gsize_t) * n);

        gsize_t head = 0;
        gsize_t tail = 0;

        dist[i] = 0;
        queue[tail++] = i;

        while (head < tail)
        {
            const gsize_t u = queue[head++];

            if (min_girth != 0 && (size_t)dist[u] * 2 + 1 >= min_girth)
            {
                break;
            }

            const Array neighbors = graph->vertices[u];
            for (gsize_t j = 0; j < neighbors.size; ++j)
            {
                const gsize_t v = neighbors.data[j];
                if (v == u)
                {
                    continue;
                }
                if (dist[v] == 255)
                {
                    dist[v] = dist[u] + 1;
                    parent[v] = u;
                    queue[tail++] = v;
                }
                else if (v != parent[u])
                {
                    const size_t cycle_len =
                        (size_t)dist[u] + (size_t)dist[v] + 1;
                    if (min_girth == 0 || cycle_len < min_girth)
                    {
                        min_girth = (gsize_t)cycle_len;
                    }
                    if (min_girth == 3)
                    {
                        return 3;
                    }
                    goto next_root;
                }
            }
        }
    next_root:;
    }

    return min_girth;
}
