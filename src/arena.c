#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "config.h"

Arena Arena_new(void)
{
    void* const memory = aligned_alloc(ARENA_ALIGNMENT, ARENA_INITIAL_SIZE);
    if (memory == nullptr)
    {
        perror("Out of Memory");
        exit(EXIT_FAILURE);
    }
    memset(memory, 0, ARENA_INITIAL_SIZE);
    return (Arena){
        .head = memory,
        .current = memory,
        .current_offset = sizeof(void*),
        .current_size = ARENA_INITIAL_SIZE,
    };
}

void Arena_free(Arena* const arena)
{
    void* node = arena->head;
    while (node)
    {
        void* const next = *(void**)node;
        free(node);
        node = next;
    }
    arena->head = nullptr;
    arena->current = nullptr;
    arena->current_offset = 0;
    arena->current_size = 0;
}

void* Arena_alloc(Arena* const arena, const size_t size)
{
    const uintptr_t current_ptr =
        (uintptr_t)(arena->current + arena->current_offset);
    // Calculating the next multiple of ARENA_ALIGNMENT
    // Assuming ARENA_ALIGNMENT is a power of 2.
    const uintptr_t aligned_ptr =
        (current_ptr + (ARENA_ALIGNMENT - 1)) & ~(ARENA_ALIGNMENT - 1);
    void* const new_position = (void*)aligned_ptr + size;
    arena->current_offset = new_position - arena->current;
    if (arena->current_offset <= arena->current_size)
    {
        return (void*)aligned_ptr;
    }
    arena->current_size *= ARENA_GROWTH_FACTOR;
    if (size + sizeof(void*) > arena->current_size)
    {
        arena->current_size = size + sizeof(void*);
    }
    void* const new_block = aligned_alloc(ARENA_ALIGNMENT, arena->current_size);
    if (new_block == nullptr)
    {
        perror("Out of Memory");
        exit(EXIT_FAILURE);
    }
    arena->current_offset = size + sizeof(void*);
    *(void**)arena->current = new_block;
    arena->current = new_block;
    *(void**)new_block = nullptr;
    return new_block + sizeof(void*);
}
