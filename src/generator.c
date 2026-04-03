#include <assert.h>

#include "arena.h"
#include "generator.h"
#include "list.h"

/**
 * @brief Generates a circular graph.
 *
 * @param arena The arena allocator.
 * @param base The base vertex index.
 * @param n The number of vertices.
 * @param k The step size.
 * @param vertices The output vertices.
 */
static void generate_circle(Arena* const arena, const gsize_t base,
                            const gsize_t n, const gsize_t k,
                            List* const vertices)
{
    for (gsize_t i = 0; i < n; ++i)
    {
        const gsize_t target = (i + k) % n;
        List* const vertex = vertices + i;
        bool present = false;
        for (gsize_t j = 0; j < vertex->size; ++j)
        {
            if (vertex->data[j] == base + target)
            {
                present = true;
                break;
            }
        }
        if (present)
        {
            continue;
        }
        List_add(vertex, arena, target + base);
        List_add(vertices + target, arena, i + base);
    }
}

Graph generate_i_graph(Arena* const perm_arena, Arena* const temp_arena,
                       const gsize_t n, const gsize_t k, const gsize_t l)
{
    assert(n > 0 && k < n && l < n && k > 0 && l > 0);
    List* const vertices = ARENA_ALLOC(temp_arena, List, n * 2);
    for (gsize_t i = 0; i < n; ++i)
    {
        vertices[i] = List_new(temp_arena, 4);
        vertices[i + n] = List_new(temp_arena, 4);
    }
    generate_circle(temp_arena, 0, n, k, vertices);
    generate_circle(temp_arena, n, n, l, vertices + n);
    for (gsize_t i = 0; i < n; ++i)
    {
        List_add(vertices + i, temp_arena, i);
        List_add(vertices + i, temp_arena, i + n);
        List_add(vertices + i + n, temp_arena, i);
        List_add(vertices + i + n, temp_arena, i + n);
    }
    Graph graph = {
        .vertices = ARENA_ALLOC(perm_arena, Array, n * 2),
        .vertex_count = n * 2,
    };
    for (gsize_t i = 0; i < n; ++i)
    {
        graph.vertices[i] = List_toArray(vertices + i, perm_arena);
        graph.vertices[i + n] = List_toArray(vertices + i + n, perm_arena);
    }
    return graph;
}
