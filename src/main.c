#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "array.h"
#include "bench.h"
#include "bitmap.h"
#include "config.h"
#include "graph.h"
#include "list.h"

/**
 * @brief Checks if a is dominated by b.
 *
 * @param a Vertex a.
 * @param b Vertex b.
 * @param skip_index The index of b in a's neighbor list.
 * @return true if a is dominated by b, false otherwise.
 */
bool is_dominated(const Array* const restrict a, const Array* const restrict b,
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

    // PART 2: Process elements AFTER the skip index
    // Reuse 'ib' from where we left off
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

bool try_remove_vertex(Arena* const restrict arena, Array* const restrict nodes,
                       const size_t i, BitMap* const restrict revisit_map,
                       List* const restrict revisit_queue)
{
    // Make the vertex data local so that the compiler knows
    // for sure that they don't change.
    // `restrict` here doesn't do anything, it's a hint for the compiler
    // that the pointer is the only pointer that points to the memory
    // location.
    Array* const restrict vertex = nodes + i;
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
        const Array* const restrict neighbor = nodes + neighbor_index;
        if (is_dominated(vertex, neighbor, j))
        {
            is_deleted = true;
            break;
        }
    }

    // More likely than not, a vertex cannot be deleted.
    if (!__builtin_expect(is_deleted, false))
    {
        return false;
    }

#ifdef DEBUG
    printf("\tEliminated node %lu\n", i);
#endif

    // Now delete this vertex.
    for (size_t j = 0; j < neighbor_count; ++j)
    {
        // Remove this vertex from all neighbors,
        // then push them to the revisit_queue if they
        // are not already there.
        const size_t neighbor_index = neighbors[j];
        Array* const restrict neighbor = nodes + neighbor_index;
        Array_removeByValue(neighbor, i);
        if (!BitMap_get(revisit_map, neighbor_index))
        {
            BitMap_set(revisit_map, neighbor_index);
            List_add(revisit_queue, arena, neighbor_index);
        }
    }

    return true;
}

bool is_copwin(Arena* const restrict arena, const Graph graph)
{
    BitMap revisit_map = BitMap_new(arena, graph.vertex_count);
    List revisit_queue = List_new(arena, 64);
    size_t delete_count = 0;

    // First scan.
    for (size_t i = 0; i < graph.vertex_count; ++i)
    {
#ifdef DEBUG
        printf("Processing node %lu\n", i);
#endif
        delete_count += try_remove_vertex(arena, graph.vertices, i,
                                          &revisit_map, &revisit_queue);
    }

    // Process the revisit queue.
    while (revisit_queue.size > 0)
    {
        const size_t i = List_pop(&revisit_queue);
        if (!BitMap_get(&revisit_map, i))
        {
            continue; // This vertex was deleted already.
        }
#ifdef DEBUG
        printf("Revisiting node %lu\n", i);
#endif
        delete_count += try_remove_vertex(arena, graph.vertices, i,
                                          &revisit_map, &revisit_queue);
    }

    // If there's one vertex left, the graph is cop-win.
    return delete_count == graph.vertex_count - 1;
}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        printf("Expect the graph file path\n");
        return 1;
    }

    Arena arena = Arena_new(ARENA_SIZE);
    const Graph graph = Graph_load(&arena, argv[1]);
    if (graph.vertices == nullptr)
    {
        return 1;
    }
    printf("Graph opened\n");
    bool result;
    BENCH(time_ns, result, is_copwin, &arena, graph);
    Arena_free(&arena); // This is optional, but it doesn't really impact the
                        // performance.
    printf("The graph is cop-win: %d\nTime spent: %lu ns\n", result, time_ns);
    return 0;
}
