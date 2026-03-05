#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"

static size_t Arena_alignOffset(const size_t offset)
{
    return (offset + 7) & ~(size_t)7;
}

Arena Arena_new(const size_t size)
{
    void* const memory = calloc(size, 1);
    if (memory == nullptr)
    {
        perror("Out of Memory");
        exit(EXIT_FAILURE);
    }
    return (Arena){
        .memory = memory,
        .used = 0,
        .size = size,
    };
}

void Arena_free(Arena* const arena)
{
    free(arena->memory);
    *arena = (Arena){};
}

void Arena_clear(Arena* const arena)
{
    memset(arena->memory, 0, arena->used);
    arena->used = 0;
}

void* Arena_alloc(Arena* const arena, const size_t size)
{
    void* const ptr = arena->memory + arena->used;
    arena->used = Arena_alignOffset(arena->used + size);
    if (arena->used > arena->size)
    {
        perror("Arena Out of Memory");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

void* Arena_allocAll(Arena* const arena)
{
    void* const ptr = arena->memory + arena->used;
    arena->used = arena->size;
    return ptr;
}
