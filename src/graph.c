#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "graph.h"

Graph Graph_load(Arena* const arena, const char* const file_path)
{
    FILE* const file = fopen(file_path, "rb");
    if (file == nullptr)
    {
        perror("Failed to open file");
        goto error;
    }
    gsize_t vertex_count;
    if (fread(&vertex_count, sizeof(vertex_count), 1, file) != 1)
    {
        perror("Failed to read vertex count");
        goto error;
    }
    Array* const vertices = Arena_alloc(arena, sizeof(Array) * vertex_count);
    for (size_t i = 0; i < vertex_count; ++i)
    {
        gsize_t neighbor_count;
        if (fread(&neighbor_count, sizeof(neighbor_count), 1, file) != 1 ||
            neighbor_count >= vertex_count)
        {
            perror("Failed to read neighbor count");
            goto error;
        }
        Array vertex = Array_new(arena, neighbor_count);
        vertices[i] = vertex;
        for (size_t j = 0; j < neighbor_count; ++j)
        {
            gsize_t neighbor_index;
            if (fread(&neighbor_index, sizeof(neighbor_index), 1, file) != 1 ||
                neighbor_index >= vertex_count)
            {
                perror("Failed to read neighbor index");
                goto error;
            }
            vertex.numbers[j] = neighbor_index;
        }
    }
    fclose(file);
    return (Graph){.vertices = vertices, .vertex_count = vertex_count};
error:
    fclose(file);
    return (Graph){.vertices = nullptr, .vertex_count = 0};
}

bool Graph_save(const Graph* const graph, const char* const file_path)
{
    FILE* const file = fopen(file_path, "wb");
    if (file == nullptr)
    {
        perror("Failed to open save file");
        goto error;
    }
    const gsize_t vertex_count = graph->vertex_count;
    if (fwrite(&vertex_count, sizeof(vertex_count), 1, file) != 1)
    {
        perror("Failed to write vertex count");
        goto error;
    }
    for (size_t i = 0; i < graph->vertex_count; ++i)
    {
        const Array vertex = graph->vertices[i];
        const gsize_t neighbor_count = vertex.size;
        if (fwrite(&neighbor_count, sizeof(neighbor_count), 1, file) != 1)
        {
            perror("Failed to write neighbor count");
            goto error;
        }
        for (size_t j = 0; j < vertex.size; ++j)
        {
            const gsize_t neighbor_index = vertex.numbers[j];
            if (fwrite(&neighbor_index, sizeof(neighbor_index), 1, file) != 1)
            {
                perror("Failed to write neighbor index");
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
