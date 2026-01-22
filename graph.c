#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "graph.h"

Graph Graph_load(Arena* const arena, const char* const file_path)
{
    FILE* const file = fopen(file_path, "rb");
    if (file == nullptr)
    {
        perror("Failed to open file\n");
        goto error;
    }
    gsize_t node_count;
    if (fread(&node_count, sizeof(node_count), 1, file) != 1)
    {
        perror("Failed to read node count\n");
        goto error;
    }
    Array* const nodes = Arena_alloc(arena, sizeof(Array) * node_count);
    for (size_t i = 0; i < node_count; ++i)
    {
        gsize_t neighbor_count;
        if (fread(&neighbor_count, sizeof(neighbor_count), 1, file) != 1 ||
            neighbor_count >= node_count)
        {
            perror("Failed to read neighbor count\n");
            goto error;
        }
        Array node = Array_new(arena, neighbor_count);
        nodes[i] = node;
        for (size_t j = 0; j < neighbor_count; ++j)
        {
            gsize_t neighbor_index;
            if (fread(&neighbor_index, sizeof(neighbor_index), 1, file) != 1 ||
                neighbor_index >= node_count)
            {
                perror("Failed to read neighbor index\n");
                goto error;
            }
            node.numbers[j] = neighbor_index;
        }
    }
    fclose(file);
    return (Graph){.nodes = nodes, .size = node_count};
error:
    fclose(file);
    return (Graph){.nodes = nullptr, .size = 0};
}

bool Graph_save(const Graph* const graph, const char* const file_path)
{
    FILE* const file = fopen(file_path, "wb");
    if (file == nullptr)
    {
        perror("Failed to open save file\n");
        goto error;
    }
    const gsize_t node_count = graph->size;
    if (fwrite(&node_count, sizeof(node_count), 1, file) != 1)
    {
        perror("Failed to write node count\n");
        goto error;
    }
    for (size_t i = 0; i < graph->size; ++i)
    {
        const Array node = graph->nodes[i];
        const gsize_t neighbor_count = node.size;
        if (fwrite(&neighbor_count, sizeof(neighbor_count), 1, file) != 1)
        {
            perror("Failed to write neighbor count\n");
            goto error;
        }
        for (size_t j = 0; j < node.size; ++j)
        {
            const gsize_t neighbor_index = node.numbers[j];
            if (fwrite(&neighbor_index, sizeof(neighbor_index), 1, file) != 1)
            {
                perror("Failed to write neighbor index\n");
                goto error;
            }
        }
    }
    fclose(file);
    return true;
error:
    fclose(file);
    return false;
}
