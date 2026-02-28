#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "array.h"
#include "bitmap.h"
#include "config.h"
#include "graph.h"
#include "list.h"
#include "result.h"

GraphLoadResult Graph_load(Arena* const arena, const char* const file_path)
{
    FILE* const file = fopen(file_path, "rb");
    if (file == nullptr)
    {
        return (GraphLoadResult)RESULT_ERROR("failed to open file");
    }
    gsize_t vertex_count;
    if (fread(&vertex_count, sizeof(vertex_count), 1, file) != 1)
    {
        fclose(file);
        return (GraphLoadResult)RESULT_ERROR("failed to read vertex count");
    }
    GsizeArray* const vertices = ARENA_ALLOC(arena, GsizeArray, vertex_count);
    for (size_t i = 0; i < vertex_count; ++i)
    {
        gsize_t neighbor_count;
        if (fread(&neighbor_count, sizeof(neighbor_count), 1, file) != 1 ||
            neighbor_count >= vertex_count)
        {
            fclose(file);
            return (GraphLoadResult)RESULT_ERROR(
                "failed to read neighbor count");
        }
        GsizeArray vertex = GsizeArray_new(arena, neighbor_count);
        vertices[i] = vertex;
        for (size_t j = 0; j < neighbor_count; ++j)
        {
            gsize_t neighbor_index;
            if (fread(&neighbor_index, sizeof(neighbor_index), 1, file) != 1 ||
                neighbor_index >= vertex_count)
            {
                fclose(file);
                return (GraphLoadResult)RESULT_ERROR(
                    "failed to read neighbor index");
            }
            vertex.data[j] = neighbor_index;
        }
    }
    fclose(file);
    const Graph graph = {.vertices = vertices, .vertex_count = vertex_count};
    return (GraphLoadResult)RESULT_OK(graph);
}

Status Graph_save(const Graph* const graph, const char* const file_path)
{
    FILE* const file = fopen(file_path, "wb");
    if (file == nullptr)
    {
        return STATUS_ERROR("failed to open file");
    }
    const gsize_t vertex_count = graph->vertex_count;
    if (fwrite(&vertex_count, sizeof(vertex_count), 1, file) != 1)
    {
        fclose(file);
        return STATUS_ERROR("failed to write vertex count");
    }
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const GsizeArray vertex = graph->vertices[i];
        const gsize_t neighbor_count = vertex.size;
        if (fwrite(&neighbor_count, sizeof(neighbor_count), 1, file) != 1)
        {
            fclose(file);
            return STATUS_ERROR("failed to write neighbor count");
        }
        for (size_t j = 0; j < vertex.size; ++j)
        {
            const gsize_t neighbor_index = vertex.data[j];
            if (fwrite(&neighbor_index, sizeof(neighbor_index), 1, file) != 1)
            {
                fclose(file);
                return STATUS_ERROR("failed to write neighbor index");
            }
        }
    }
    fclose(file);
    return STATUS_OK;
}

Graph Graph_random(Arena* const perm_arena, Arena* const temp_arena,
                   const gsize_t n, const double p)
{
    const double p_adjusted = ((double)n * p - 1.) / (double)(n - 1);
    const int p_cap = round(p_adjusted * (double)RAND_MAX);
    GsizeList* const vertices = ARENA_ALLOC(temp_arena, GsizeList, n);
    for (size_t i = 0; i < n - 1; ++i)
    {
        vertices[i] = GsizeList_new(temp_arena, 16);
        GsizeList_add(vertices + i, temp_arena, i + 1);
    }
    vertices[n - 1] = GsizeList_new(temp_arena, 16);
    GsizeList_add(vertices + n - 1, temp_arena, 0);
    for (size_t i = 0; i < n - 1; ++i)
    {
        for (size_t j = 0; j <= i; ++j)
        {
            if (p_cap >= rand())
            {
                GsizeList_add(vertices + i, temp_arena, j);
            }
        }
        for (size_t j = i + 2; j < n; ++j)
        {
            if (p_cap >= rand())
            {
                GsizeList_add(vertices + i, temp_arena, j);
            }
        }
    }
    for (size_t j = 1; j < n; ++j)
    {
        if (p_cap >= rand())
        {
            GsizeList_add(vertices + n - 1, temp_arena, j);
        }
    }
    Graph graph = {
        .vertices = ARENA_ALLOC(perm_arena, GsizeArray, n),
        .vertex_count = n,
    };
    for (size_t i = 0; i < n; ++i)
    {
        GsizeArray vertex = GsizeArray_new(perm_arena, vertices[i].size);
        memcpy(vertex.data, vertices[i].data,
               sizeof(gsize_t) * vertices[i].size);
        graph.vertices[i] = vertex;
    }
    return graph;
}

Graph Graph_copy(Arena* const arena, const Graph* const original)
{
    Graph graph = {.vertices =
                       ARENA_ALLOC(arena, GsizeArray, original->vertex_count),
                   .vertex_count = original->vertex_count};
    for (gsize_t i = 0; i < original->vertex_count; ++i)
    {
        GsizeArray vertex = GsizeArray_new(arena, original->vertices[i].size);
        memcpy(vertex.data, original->vertices[i].data,
               sizeof(gsize_t) * original->vertices[i].size);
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
static GraphReadNumberResult Graph_readNumber(FILE* const file)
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

/**
 * @brief The comparison function for neighbor lists.
 *
 * @param a The first element.
 * @param b The second element.
 * @return 1 if a > b; -1 if a < b; 0 if a = b.
 */
static int Graph_compareNeighbor(const void* const a, const void* const b)
{
    const gsize_t n1 = *(const gsize_t*)a;
    const gsize_t n2 = *(const gsize_t*)b;
    if (n1 > n2)
    {
        return 1;
    }
    if (n1 < n2)
    {
        return -1;
    }
    return 0;
}

RESULT_DEFINE(GsizeList) CountVerticesResult;

/**
 * @brief Counts the number of vertices and the length of each vertex in a graph
 * text file.
 *
 * @param arena The arena allocator.
 * @param file The file stream.
 * @return A list of the lengths of each vertex in order.
 */
static CountVerticesResult Graph_countVertices(Arena* const arena,
                                               FILE* const file)
{
    GsizeList vertex_sizes = GsizeList_new(arena, 64);
    char c;
    gsize_t vertex_size = 1;
    while ((c = fgetc(file)) != EOF)
    {
        if (c == ',')
        {
            ++vertex_size;
        }
        else if (c == '\n')
        {
            GsizeList_add(&vertex_sizes, arena, vertex_size);
            vertex_size = 1;
        }
        else if (c < '0' || c > '9')
        {
            return (CountVerticesResult)RESULT_ERROR(
                "invalid character in graph text file");
        }
    }
    // List_add(&vertex_sizes, arena, vertex_size);
    return (CountVerticesResult)RESULT_OK(vertex_sizes);
}

Status Graph_compile(Arena* const arena, const char* const dst_path,
                     const char* const src_path)
{
    FILE* const src_file = fopen(src_path, "r");
    if (src_file == nullptr)
    {
        return STATUS_ERROR("failed to open text file");
    }
    const auto count_vertices_result = Graph_countVertices(arena, src_file);
    if (!count_vertices_result.success)
    {
        fclose(src_file);
        return RESULT_TO_STATUS(count_vertices_result);
    }
    const GsizeList vertex_sizes = count_vertices_result.value.data;
    if (fseek(src_file, 0, SEEK_SET))
    {
        fclose(src_file);
        return STATUS_ERROR("failed to read text file");
    }
    Graph graph = {.vertices =
                       ARENA_ALLOC(arena, GsizeArray, vertex_sizes.size),
                   .vertex_count = vertex_sizes.size};
    for (gsize_t i = 0; i < vertex_sizes.size; ++i)
    {
        const gsize_t vertex_size = vertex_sizes.data[i];
        GsizeArray vertex = GsizeArray_new(arena, vertex_size);
        for (gsize_t j = 0; j < vertex_size; ++j)
        {
            const auto read_number_result = Graph_readNumber(src_file);
            if (!read_number_result.success)
            {
                fclose(src_file);
                return RESULT_TO_STATUS(read_number_result);
            }
            vertex.data[j] = read_number_result.value.data;
        }
        qsort(vertex.data, vertex.size, sizeof(gsize_t), Graph_compareNeighbor);
        graph.vertices[i] = vertex;
    }
    fclose(src_file);
    const auto save_status = Graph_save(&graph, dst_path);
    if (!save_status.success)
    {
        return save_status;
    }
    return STATUS_OK;
}

typedef struct Configuration
{
    gsize_t cop, robber;
} Configuration;

LIST_DEFINE(Configuration, Queue);

bool Graph_isCopwin(const Graph* const graph, Arena* const perm_arena,
                    Arena* const temp_arena)
{
    const Graph inverted = Graph_invert(graph, perm_arena, temp_arena);
    Arena_clear(temp_arena);
    const size_t n = graph->vertex_count;
    BitMap cop_state = BitMap_new(temp_arena, n * n); // c_{xy}
    gsize_t* const robber_state =
        ARENA_ALLOC(temp_arena, gsize_t, n * n); // r_{xy}
    size_t capture_counter = n * 2;
    Queue queue = Queue_new(temp_arena, n);
    for (size_t i = 0; i < n; ++i)
    {
        for (size_t j = 0; j < n; ++j)
        {
            robber_state[i * n + j] = inverted.vertices[i].size;
        }
        BitMap_set(&cop_state, i * i + i);
        robber_state[i * i + i] = 0;
        Queue_add(&queue, temp_arena, (Configuration){.cop = i, .robber = i});
    }
    while (queue.size > 0)
    {
        const Configuration configuration = Queue_pop(&queue);
        const GsizeArray cop_vertex = inverted.vertices[configuration.cop];
        for (size_t i = 0; i < cop_vertex.size; ++i)
        {
            const gsize_t next_cop_pos = cop_vertex.data[i];
            const size_t index = next_cop_pos * n + configuration.robber;
            if (BitMap_get(&cop_state, index))
            {
                continue;
            }
            ++capture_counter;
            BitMap_set(&cop_state, index);
            const GsizeArray robber_vertex =
                inverted.vertices[configuration.robber];
            for (size_t j = 0; j < robber_vertex.size; ++j)
            {
                const gsize_t next_robber_pos = robber_vertex.data[i];
                const size_t index = next_cop_pos * n + next_robber_pos;
                --robber_state[index];
                if (robber_state[index] == 0)
                {
                    ++capture_counter;
                    Queue_add(&queue, temp_arena,
                              (Configuration){
                                  .cop = next_cop_pos,
                                  .robber = next_robber_pos,
                              });
                }
            }
        }
    }
    return capture_counter == n * n * 2;
}

static gsize_t Graph_countArcs(const Graph* const graph)
{
    gsize_t count = 0;
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        count += graph->vertices[i].size;
    }
    return count;
}

static double Graph_calcDensity(const gsize_t vertex_count,
                                const gsize_t arc_count)
{
    const double max_arc_count = (double)vertex_count * (double)vertex_count;
    return (double)arc_count / max_arc_count;
}

size_t Graph_getRamUsage(const gsize_t vertex_count, const gsize_t arc_count)
{
    return (size_t)vertex_count * sizeof(GsizeArray) +
           (size_t)arc_count * sizeof(gsize_t);
}

size_t Graph_getDiskUsage(const gsize_t vertex_count, const gsize_t arc_count)
{
    return sizeof(gsize_t) + (size_t)vertex_count * sizeof(gsize_t) +
           (size_t)arc_count * sizeof(gsize_t);
}

GraphInfo Graph_getInfo(const Graph* const graph)
{
    const gsize_t arc_count = Graph_countArcs(graph);
    const double density = Graph_calcDensity(graph->vertex_count, arc_count);
    const size_t ram_usage = Graph_getRamUsage(graph->vertex_count, arc_count);
    const size_t disk_usage =
        Graph_getDiskUsage(graph->vertex_count, arc_count);
    return (GraphInfo){
        .vertex_count = graph->vertex_count,
        .arc_count = arc_count,
        .density = density,
        .ram_usage = ram_usage,
        .disk_usage = disk_usage,
    };
}

Graph Graph_invert(const Graph* const graph, Arena* const perm_arena,
                   Arena* const temp_arena)
{
    GsizeList* const vertices =
        ARENA_ALLOC(temp_arena, GsizeList, graph->vertex_count);
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        vertices[i] = GsizeList_new(temp_arena, 16);
    }
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const GsizeArray original_vertex = graph->vertices[i];
        for (size_t j = 0; j < original_vertex.size; ++j)
        {
            const gsize_t neighbor_index = original_vertex.data[j];
            GsizeList_add(vertices + neighbor_index, temp_arena, j);
        }
    }
    Graph inverted = {
        .vertices = ARENA_ALLOC(perm_arena, GsizeArray, graph->vertex_count),
        .vertex_count = graph->vertex_count,
    };
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        GsizeArray vertex = GsizeArray_new(perm_arena, vertices[i].size);
        memcpy(vertex.data, vertices[i].data,
               sizeof(gsize_t) * vertices[i].size);
        inverted.vertices[i] = vertex;
    }
    return inverted;
}
