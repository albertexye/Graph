#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"

Arena Arena_new(const size_t size)
{
    void* const memory = aligned_alloc(ARENA_ALIGNMENT, size);
    assert(memory != nullptr && "Failed to allocate Arena");
    memset(memory, 0, size);
    return (Arena){.memory = memory,
                   .position = memory,
#ifdef DEBUG
                   .size = size
#endif
    };
}

void Arena_free(Arena* const arena)
{
    free(arena->memory);
    arena->memory = nullptr;
    arena->position = nullptr;
#ifdef DEBUG
    arena->size = 0;
#endif
}

void* Arena_alloc(Arena* const arena, const size_t size)
{
    const uintptr_t current_ptr = (uintptr_t)arena->position;
    // Calculating the next multiple of ARENA_ALIGNMENT
    // Assuming ARENA_ALIGNMENT is a power of 2.
    const uintptr_t aligned_ptr =
        (current_ptr + (ARENA_ALIGNMENT - 1)) & ~(ARENA_ALIGNMENT - 1);
    void* const new_position = (void*)aligned_ptr + size;

#ifdef DEBUG
    const size_t offset = (size_t)(new_position - arena->memory);
    assert(offset <= arena->size && "Arena out of memory");
#endif

    arena->position = new_position;
    return (void*)aligned_ptr;
}
