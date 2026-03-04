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

static constexpr size_t GSIZE_MAX = (1ULL << (sizeof(gsize_t) * 8)) - 1;
static constexpr size_t ESIZE_MAX = (1ULL << (sizeof(esize_t) * 8)) - 1;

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
        esize_t neighbor_count;
        if (fread(&neighbor_count, sizeof(neighbor_count), 1, file) != 1 ||
            neighbor_count > vertex_count || neighbor_count == 0)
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
        const esize_t neighbor_count = vertex.size;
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

GraphRandomResult Graph_randomWithP(Arena* const perm_arena,
                                    Arena* const temp_arena, const gsize_t n,
                                    const double p)
{
    assert(n > 0 && p > 0. && p <= 1.);
    const int p_cap = (int)(p * (double)RAND_MAX);
    GsizeList* const vertices = ARENA_ALLOC(temp_arena, GsizeList, n);

    // Calculate how much memory we should pre-allocate
    // The random process will result in a binomial distribution,
    // the mean length is n * p + 1, while the std dev is sqrt(n*p*(1-p))
    const double mean_len = (double)n * p + 1.;
    const double std_dev = sqrt((double)n * p * (1. - p));
    // We allocate mean + 1*std_dev elements to cover 84% of the cases.
    const size_t prealloc_size = (size_t)round(mean_len + std_dev);

    for (size_t i = 0; i < n - 1; ++i)
    {
        vertices[i] = GsizeList_new(temp_arena, prealloc_size);
        GsizeList_add(vertices + i, temp_arena, i + 1);
    }
    vertices[n - 1] = GsizeList_new(temp_arena, prealloc_size);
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
    for (size_t i = 0; i < n; ++i)
    {
        const GsizeList vertex = vertices[i];
        if (vertex.size > ESIZE_MAX)
        {
            return (GraphRandomResult)RESULT_ERROR(
                "arc count integer overflow");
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
               sizeof(vertices[i].data[0]) * vertices[i].size);
        graph.vertices[i] = vertex;
    }
    return (GraphRandomResult)RESULT_OK(graph);
}

GraphRandomResult Graph_randomWithDensity(Arena* const perm_arena,
                                          Arena* const temp_arena,
                                          const gsize_t n, const double density)
{
    assert(density > 1. / (double)n);
    const double p = ((double)n * density - 1.) / (double)(n - 1);
    return Graph_randomWithP(perm_arena, temp_arena, n, p);
}

GraphRandomResult Graph_randomWithDegree(Arena* const perm_arena,
                                         Arena* const temp_arena,
                                         const gsize_t n, const double degree)
{
    assert(n > 0 && degree >= 1.0);
    const double p = (degree - 1.0) / (double)n;
    return Graph_randomWithP(perm_arena, temp_arena, n, p);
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

RESULT_DEFINE(EsizeList) CountVerticesResult;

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
    EsizeList vertex_sizes = EsizeList_new(arena, 64);
    char c;
    esize_t vertex_size = 1;
    while ((c = fgetc(file)) != EOF)
    {
        if (c == ',')
        {
            if (vertex_size == ESIZE_MAX)
            {
                return (CountVerticesResult)RESULT_ERROR(
                    "neighbor count integer overflow");
            }
            ++vertex_size;
        }
        else if (c == '\n')
        {
            EsizeList_add(&vertex_sizes, arena, vertex_size);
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

GraphCompileResult Graph_compile(Arena* const perm_arena,
                                 Arena* const temp_arena,
                                 const char* const src_path)
{
    FILE* const src_file = fopen(src_path, "r");
    if (src_file == nullptr)
    {
        return (GraphCompileResult)RESULT_ERROR("failed to open text file");
    }
    const auto count_vertices_result =
        Graph_countVertices(temp_arena, src_file);
    if (!count_vertices_result.success)
    {
        fclose(src_file);
        return (GraphCompileResult)RESULT_CONVERT(count_vertices_result);
    }
    const EsizeList vertex_sizes = count_vertices_result.value.data;
    if (fseek(src_file, 0, SEEK_SET))
    {
        fclose(src_file);
        return (GraphCompileResult)RESULT_ERROR("failed to read text file");
    }
    Graph graph = {.vertices =
                       ARENA_ALLOC(perm_arena, GsizeArray, vertex_sizes.size),
                   .vertex_count = vertex_sizes.size};
    for (gsize_t i = 0; i < vertex_sizes.size; ++i)
    {
        const gsize_t vertex_size = vertex_sizes.data[i];
        GsizeArray vertex = GsizeArray_new(perm_arena, vertex_size);
        for (gsize_t j = 0; j < vertex_size; ++j)
        {
            const auto read_number_result = Graph_readNumber(src_file);
            if (!read_number_result.success)
            {
                fclose(src_file);
                return (GraphCompileResult)RESULT_CONVERT(read_number_result);
            }
            vertex.data[j] = read_number_result.value.data;
        }
        graph.vertices[i] = vertex;
    }
    fclose(src_file);
    return (GraphCompileResult)RESULT_OK(graph);
}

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

Status Graph_decompile(const Graph* const graph, const char* const dst_path)
{
    FILE* const file = fopen(dst_path, "wb");
    if (file == nullptr)
    {
        return STATUS_ERROR("failed to open file");
    }
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const GsizeArray vertex = graph->vertices[i];
        const auto status = Graph_writeNumber(file, vertex.data[0]);
        if (!status.success)
        {
            fclose(file);
            return status;
        }
        for (size_t j = 1; j < vertex.size; ++j)
        {
            if (fputc(',', file) == EOF)
            {
                fclose(file);
                return STATUS_ERROR("failed to write comma");
            }
            const auto status = Graph_writeNumber(file, vertex.data[j]);
            if (!status.success)
            {
                fclose(file);
                return status;
            }
        }
        if (fputc('\n', file) == EOF)
        {
            fclose(file);
            return STATUS_ERROR("failed to write new line");
        }
    }
    fclose(file);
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
    esize_t* const robber_state =
        ARENA_ALLOC(temp_arena, esize_t, n * n); // r_{xy}
    size_t capture_counter = n * 2;
    Queue queue = Queue_new(temp_arena, n * 2); // r_{xy} to process
    // Initialize robber_state
    for (size_t i = 0; i < n; ++i)
    {
        // i is the cop position
        for (size_t j = 0; j < n; ++j)
        {
            // j is the robber position
            // So, r_{ij} has c_{xj} as the previous moves,
            // where x is within N_G(i)
            robber_state[i * n + j] = graph->vertices[j].size;
        }
        robber_state[i * n + i] = 0;
        // r_{ii} is to be processed, because it's a capture config
        Queue_add(&queue, temp_arena, (Configuration){.cop = i, .robber = i});
    }
    // Initialize cop_state
    for (size_t i = 0; i < n; ++i)
    {
        // c_{ii} is marked as captured
        BitMap_set(&cop_state, i * n + i);
        const GsizeArray robber_vertex = inverted.vertices[i];
        for (size_t j = 0; j < robber_vertex.size; ++j)
        {
            // r_{ij} is the previous move
            const gsize_t prev_r_pos = robber_vertex.data[j];
            const size_t index = i * n + prev_r_pos;
            if (robber_state[index] == 0)
            {
                continue;
            }
            // Decrease the counter for the previous move
            --robber_state[index];
            // If the counter becomes 0, all of the previous move's neighbors
            // are captured, so the previous move is also captured.
            if (robber_state[index] == 0)
            {
                ++capture_counter;
                // Add this previous move to the queue to process later.
                Queue_add(&queue, temp_arena,
                          (Configuration){
                              .cop = i,
                              .robber = prev_r_pos,
                          });
            }
        }
    }
    while (queue.size > 0)
    {
        // configuration is r_{xy} that is newly captured
        const Configuration config = Queue_pop(&queue);
        const GsizeArray cop_vertex = inverted.vertices[config.cop];
        // Mark its previous c_{zy} vertices as captured.
        for (size_t i = 0; i < cop_vertex.size; ++i)
        {
            const gsize_t prev_c_pos = cop_vertex.data[i];
            const size_t index = prev_c_pos * n + config.robber;
            // Skip if already captured.
            if (BitMap_get(&cop_state, index))
            {
                continue;
            }
            ++capture_counter;
            BitMap_set(&cop_state, index);
            const GsizeArray robber_vertex = inverted.vertices[config.robber];
            // Decrease the counters for r_{za}, where a is the previous robber
            // move.
            for (size_t j = 0; j < robber_vertex.size; ++j)
            {
                const gsize_t prev_r_pos = robber_vertex.data[j];
                const size_t index = prev_c_pos * n + prev_r_pos;
                if (robber_state[index] == 0)
                {
                    continue;
                }
                --robber_state[index];
                // All neighbors of r_{za} are captured, so r_{za} is also
                // captured.
                if (robber_state[index] == 0)
                {
                    ++capture_counter;
                    Queue_add(&queue, temp_arena,
                              (Configuration){
                                  .cop = prev_c_pos,
                                  .robber = prev_r_pos,
                              });
                }
            }
        }
    }
    return capture_counter == n * n * 2;
}

[[nodiscard]] static gsize_t Graph_countArcs(const Graph* const graph)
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

static double Graph_calcAverageDegree(const gsize_t vertex_count,
                                      const gsize_t arc_count)
{
    return (double)arc_count / (double)vertex_count;
}

static size_t Graph_getRamUsage(const gsize_t vertex_count,
                                const gsize_t arc_count)
{
    return (size_t)vertex_count * sizeof(GsizeArray) +
           (size_t)arc_count * sizeof(gsize_t);
}

static size_t Graph_getDiskUsage(const gsize_t vertex_count,
                                 const gsize_t arc_count)
{
    return sizeof(gsize_t) + (size_t)vertex_count * sizeof(esize_t) +
           (size_t)arc_count * sizeof(gsize_t);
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
    return (GraphInfo){
        .vertex_count = graph->vertex_count,
        .arc_count = arc_count,
        .density = density,
        .average_degree = average_degree,
        .ram_usage = ram_usage,
        .disk_usage = disk_usage,
    };
}

Graph Graph_invert(const Graph* const graph, Arena* const perm_arena,
                   Arena* const temp_arena)
{
    EsizeArray vertex_sizes = EsizeArray_new(temp_arena, graph->vertex_count);
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const GsizeArray original_vertex = graph->vertices[i];
        for (size_t j = 0; j < original_vertex.size; ++j)
        {
            const gsize_t neighbor_index = original_vertex.data[j];
            ++vertex_sizes.data[neighbor_index];
        }
    }
    Graph inverted = {
        .vertices = ARENA_ALLOC(perm_arena, GsizeArray, graph->vertex_count),
        .vertex_count = graph->vertex_count,
    };
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        inverted.vertices[i] = GsizeArray_new(perm_arena, vertex_sizes.data[i]);
    }
    memset(vertex_sizes.data, 0,
           sizeof(vertex_sizes.data[0]) * vertex_sizes.size);
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const GsizeArray original_vertex = graph->vertices[i];
        for (size_t j = 0; j < original_vertex.size; ++j)
        {
            const gsize_t neighbor_index = original_vertex.data[j];
            inverted.vertices[neighbor_index]
                .data[vertex_sizes.data[neighbor_index]] = i;
            ++vertex_sizes.data[neighbor_index];
        }
    }
    return inverted;
}
