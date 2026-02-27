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
    Array* const vertices = Arena_alloc(arena, sizeof(Array) * vertex_count);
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
        Array vertex = Array_new(arena, neighbor_count);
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
            vertex.numbers[j] = neighbor_index;
        }
    }
    fclose(file);
    const Graph graph = {.vertices = vertices, .vertex_count = vertex_count};
    return (GraphLoadResult)RESULT_OK(graph);
}

GraphSaveStatus Graph_save(const Graph* const graph,
                           const char* const file_path)
{
    FILE* const file = fopen(file_path, "wb");
    if (file == nullptr)
    {
        return (GraphSaveStatus)STATUS_ERROR("failed to open file");
    }
    const gsize_t vertex_count = graph->vertex_count;
    if (fwrite(&vertex_count, sizeof(vertex_count), 1, file) != 1)
    {
        fclose(file);
        return (GraphSaveStatus)STATUS_ERROR("failed to write vertex count");
    }
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const Array vertex = graph->vertices[i];
        const gsize_t neighbor_count = vertex.size;
        if (fwrite(&neighbor_count, sizeof(neighbor_count), 1, file) != 1)
        {
            fclose(file);
            return (GraphSaveStatus)STATUS_ERROR(
                "failed to write neighbor count");
        }
        for (size_t j = 0; j < vertex.size; ++j)
        {
            const gsize_t neighbor_index = vertex.numbers[j];
            if (fwrite(&neighbor_index, sizeof(neighbor_index), 1, file) != 1)
            {
                fclose(file);
                return (GraphSaveStatus)STATUS_ERROR(
                    "failed to write neighbor index");
            }
        }
    }
    fclose(file);
    return (GraphSaveStatus)STATUS_OK;
}

Graph Graph_random(Arena* const perm_arena, Arena* const temp_arena,
                   const gsize_t n, const double p)
{
    const double p_adjusted = ((double)n * p - 1.) / (double)(n - 1);
    const int p_cap = round(p_adjusted * (double)RAND_MAX);
    List* const vertices = Arena_alloc(temp_arena, n * sizeof(List));
    for (size_t i = 0; i < n - 1; ++i)
    {
        vertices[i] = List_new(temp_arena, 16);
        List_add(vertices + i, temp_arena, i + 1);
    }
    vertices[n - 1] = List_new(temp_arena, 16);
    List_add(vertices + n - 1, temp_arena, 0);
    for (size_t i = 0; i < n - 1; ++i)
    {
        for (size_t j = 0; j <= i; ++j)
        {
            if (p_cap >= rand())
            {
                List_add(vertices + i, temp_arena, j);
            }
        }
        for (size_t j = i + 2; j < n; ++j)
        {
            if (p_cap >= rand())
            {
                List_add(vertices + i, temp_arena, j);
            }
        }
    }
    for (size_t j = 1; j < n; ++j)
    {
        if (p_cap >= rand())
        {
            List_add(vertices + n - 1, temp_arena, j);
        }
    }
    Graph graph = {
        .vertices = Arena_alloc(perm_arena, sizeof(Array) * n),
        .vertex_count = n,
    };
    for (size_t i = 0; i < n; ++i)
    {
        graph.vertices[i] = List_toArray(vertices + i, perm_arena);
    }
    return graph;
}

Graph Graph_copy(Arena* const arena, const Graph* const original)
{
    Graph graph = {
        .vertices = Arena_alloc(arena, sizeof(Array) * original->vertex_count),
        .vertex_count = original->vertex_count};
    for (gsize_t i = 0; i < original->vertex_count; ++i)
    {
        Array vertex = Array_new(arena, original->vertices[i].size);
        memcpy(vertex.numbers, original->vertices[i].numbers,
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

RESULT_DEFINE(List) CountVerticesResult;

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
    List vertex_sizes = List_new(arena, 64);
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
            List_add(&vertex_sizes, arena, vertex_size);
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

GraphCompileStatus Graph_compile(Arena* const arena, const char* const dst_path,
                                 const char* const src_path)
{
    FILE* const src_file = fopen(src_path, "r");
    if (src_file == nullptr)
    {
        return (GraphCompileStatus)STATUS_ERROR("failed to open text file");
    }
    const auto count_vertices_result = Graph_countVertices(arena, src_file);
    if (!count_vertices_result.success)
    {
        fclose(src_file);
        return (GraphCompileStatus)RESULT_TO_STATUS(count_vertices_result);
    }
    const List vertex_sizes = count_vertices_result.value.data;
    if (fseek(src_file, 0, SEEK_SET))
    {
        fclose(src_file);
        return (GraphCompileStatus)STATUS_ERROR("failed to read text file");
    }
    Graph graph = {.vertices =
                       Arena_alloc(arena, sizeof(Array) * vertex_sizes.size),
                   .vertex_count = vertex_sizes.size};
    for (gsize_t i = 0; i < vertex_sizes.size; ++i)
    {
        const gsize_t vertex_size = vertex_sizes.numbers[i];
        Array vertex = Array_new(arena, vertex_size);
        for (gsize_t j = 0; j < vertex_size; ++j)
        {
            const auto read_number_result = Graph_readNumber(src_file);
            if (!read_number_result.success)
            {
                fclose(src_file);
                return (GraphCompileStatus)RESULT_TO_STATUS(read_number_result);
            }
            vertex.numbers[j] = read_number_result.value.data;
        }
        qsort(vertex.numbers, vertex.size, sizeof(gsize_t),
              Graph_compareNeighbor);
        graph.vertices[i] = vertex;
    }
    fclose(src_file);
    const auto save_status = Graph_save(&graph, dst_path);
    if (!save_status.success)
    {
        return (GraphCompileStatus)STATUS_CONVERT(save_status);
    }
    return (GraphCompileStatus)STATUS_OK;
}

/**
 * @brief Checks if a is dominated by b.
 *
 * @param a Vertex a.
 * @param b Vertex b.
 * @param skip_index The index of b in a's neighbor list.
 * @return true if a is dominated by b, false otherwise.
 */
static bool Graph_isVertexDominated(const Array* const restrict a,
                                    const Array* const restrict b,
                                    const size_t skip_index)
{
    const size_t size_a = a->size;
    const size_t size_b = b->size;
    if (size_a - 1 > size_b)
    {
        return false;
    }
    const gsize_t* const restrict list_a = a->numbers;
    const gsize_t* const restrict list_b = b->numbers;
    size_t ib = 0;
    for (size_t ia = 0; ia < skip_index;)
    {
        if (ib >= size_b)
        {
            return false;
        }
        const gsize_t value_a = list_a[ia];
        const gsize_t value_b = list_b[ib];
        if (value_a < value_b)
        {
            return false; // 'a' has an element not in 'b'
        }
        else if (value_a == value_b)
        {
            ia++;
            ib++;
        }
        else
        {
            ib++;
        }
    }
    for (size_t ia = skip_index + 1; ia < size_a;)
    {
        if (ib >= size_b)
        {
            return false;
        }
        const gsize_t value_a = list_a[ia];
        const gsize_t value_b = list_b[ib];
        if (value_a < value_b)
        {
            return false;
        }
        else if (value_a == value_b)
        {
            ia++;
            ib++;
        }
        else
        {
            ib++;
        }
    }
    return true;
}

/**
 * @brief Removes the vertex if it's dominated.
 *
 * @param arena The arena allocator.
 * @param vertices All vertices on the graph.
 * @param i The index of the vertex to check.
 * @param revisit_map The bitmap that marks which vertices are to be revisited.
 * @param revisit_queue The vertex queue to revisit later.
 * @return true if the vertex is removed; false otherwise.
 */
static bool Graph_removeVertexIfDominated(Arena* const restrict arena,
                                          Array* const restrict vertices,
                                          const size_t i,
                                          BitMap* const restrict revisit_map,
                                          List* const restrict revisit_queue)
{
    // Make the vertex data local so that the compiler knows
    // for sure that they don't change.
    // `restrict` here doesn't do anything, it's a hint for the compiler
    // that the pointer is the only pointer that points to the memory
    // location.
    Array* const restrict vertex = vertices + i;
    const size_t neighbor_count = vertex->size;
    const gsize_t* const restrict neighbors =
        __builtin_assume_aligned(vertex->numbers, 32);

    // Remove this vertex from the revisit_map.
    BitMap_unset(revisit_map, i);

    // Scan neighbors.
    bool is_deleted = false;
    for (size_t j = 0; j < neighbor_count; ++j)
    {
        const size_t neighbor_index = neighbors[j];
        const Array* const restrict neighbor = vertices + neighbor_index;
        if (Graph_isVertexDominated(vertex, neighbor, j))
        {
            is_deleted = true;
            break;
        }
    }

    if (!is_deleted)
    {
        return false;
    }

#ifdef DEBUG
    printf("\tEliminated vertex %lu\n", i);
#endif

    // Now delete this vertex.
    for (size_t j = 0; j < neighbor_count; ++j)
    {
        // Remove this vertex from all neighbors,
        // then push them to the revisit_queue if they
        // are not already there.
        const size_t neighbor_index = neighbors[j];
        Array* const restrict neighbor = vertices + neighbor_index;
        Array_removeByValue(neighbor, i);
        if (!BitMap_get(revisit_map, neighbor_index))
        {
            BitMap_set(revisit_map, neighbor_index);
            List_add(revisit_queue, arena, neighbor_index);
        }
    }

    return true;
}

bool Graph_isCopwin(Graph* const restrict graph, Arena* const restrict arena)
{
    BitMap revisit_map = BitMap_new(arena, graph->vertex_count);
    List revisit_queue = List_new(arena, 64);
    size_t remove_count = 0;

    // First scan.
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        remove_count += Graph_removeVertexIfDominated(
            arena, graph->vertices, i, &revisit_map, &revisit_queue);
    }

    // Process the revisit queue.
    while (revisit_queue.size > 0)
    {
        const size_t i = List_pop(&revisit_queue);
        if (!BitMap_get(&revisit_map, i))
        {
            continue; // This vertex was removed already.
        }
        remove_count += Graph_removeVertexIfDominated(
            arena, graph->vertices, i, &revisit_map, &revisit_queue);
    }

    // If there's one vertex left, the graph is cop-win.
    return remove_count == graph->vertex_count - 1;
}

gsize_t Graph_countArcs(const Graph* const graph)
{
    gsize_t count = 0;
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        count += graph->vertices[i].size;
    }
    return count;
}

double Graph_calcDensity(const Graph* const graph)
{
    const double vertex_count = graph->vertex_count;
    const double max_arc_count = vertex_count * vertex_count;
    const double arc_count = Graph_countArcs(graph);
    return arc_count / max_arc_count;
}

Graph Graph_invert(const Graph* const graph, Arena* const perm_arena,
                   Arena* const temp_arena)
{
    List* const vertices =
        Arena_alloc(temp_arena, sizeof(List) * graph->vertex_count);
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        vertices[i] = List_new(temp_arena, 16);
    }
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const Array original_vertex = graph->vertices[i];
        for (size_t j = 0; j < original_vertex.size; ++j)
        {
            const gsize_t neighbor_index = original_vertex.numbers[j];
            List_add(vertices + neighbor_index, temp_arena, j);
        }
    }
    Graph inverted = {
        .vertices =
            Arena_alloc(perm_arena, sizeof(Array) * graph->vertex_count),
        .vertex_count = graph->vertex_count,
    };
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        inverted.vertices[i] = List_toArray(vertices + i, perm_arena);
    }
    return inverted;
}

size_t Graph_getRamSize(const Graph* const graph)
{
    return graph->vertex_count * sizeof(Array) +
           Graph_countArcs(graph) * sizeof(gsize_t);
}
