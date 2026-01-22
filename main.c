#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "array.h"
#include "bitmap.h"
#include "config.h"
#include "graph.h"
#include "list.h"

bool try_delete_node(Arena* const arena, Array* const nodes, const size_t i,
                     gsize_t* const neighbor_map, BitMap* const revisit_map,
                     List* const revisit_queue)
{
    Array* const node = nodes + i;
    BitMap_unset(revisit_map, i);
    for (size_t j = 0; j < node->size; ++j)
    {
        const size_t neighbor_index = node->numbers[j];
        neighbor_map[neighbor_index] = 1;
    }
    for (size_t j = 0; j < node->size; ++j)
    {
        const size_t neighbor_index = node->numbers[j];
        const Array neighbor = nodes[neighbor_index];
        for (size_t k = 0; k < neighbor.size; ++k)
        {
            ++neighbor_map[neighbor.numbers[k]];
        }
    }
    bool is_deleted = false;
    for (size_t j = 0; j < node->size; ++j)
    {
        const size_t neighbor_index = node->numbers[j];
        if (neighbor_map[neighbor_index] != node->size)
        {
            continue;
        }
#ifdef DEBUG
        printf("\tEliminated node %lu\n", i);
#endif
        is_deleted = true;
        break;
    }
    if (!is_deleted)
    {
        return false;
    }
    for (size_t j = 0; j < node->size; ++j)
    {
        const size_t neighbor_index = node->numbers[j];
        Array* const neighbor = nodes + neighbor_index;
        Array_removeByValue(neighbor, i);
        if (BitMap_get(revisit_map, neighbor_index))
        {
            continue;
        }
        BitMap_set(revisit_map, neighbor_index);
        List_add(revisit_queue, arena, neighbor_index);
    }
    node->size = 0;
    return true;
}

bool can_simplify(Arena* const arena, const Graph graph)
{
    gsize_t* const neighbor_map =
        Arena_alloc(arena, graph.size * sizeof(gsize_t));
    BitMap revisit_map = BitMap_new(arena, graph.size);
    List revisit_queue = List_new(arena, 8);
    size_t delete_count = 0;
    for (size_t i = 0; i < graph.size; ++i)
    {
#ifdef DEBUG
        printf("Processing node %lu\n", i);
#endif
        delete_count += try_delete_node(arena, graph.nodes, i, neighbor_map,
                                        &revisit_map, &revisit_queue);
    }
    while (revisit_queue.size > 0)
    {
        const size_t i = List_pop(&revisit_queue);
#ifdef DEBUG
        printf("Revisiting node %lu\n", i);
#endif
        delete_count += try_delete_node(arena, graph.nodes, i, neighbor_map,
                                        &revisit_map, &revisit_queue);
    }
    return delete_count == graph.size - 1;
}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        printf("Expect the graph file path\n");
        return 1;
    }
    Arena arena = Arena_new(1024 * 1024);
    const Graph graph = Graph_load(&arena, argv[1]);
    if (graph.nodes == nullptr)
    {
        return 1;
    }
    printf("Graph opened\n");
    const bool result = can_simplify(&arena, graph);
    Arena_free(&arena);
    printf("The graph can be simplified to 1 node: %d\n", result);
    return 0;
}
