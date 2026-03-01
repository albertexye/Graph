#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "config.h"

static size_t Arena_getBlockSize(const Arena* const arena)
{
    return *(size_t*)(arena->block + sizeof(void*));
}

static void Arena_setBlockSize(Arena* const arena, const size_t size)
{
    *(size_t*)(arena->block + sizeof(void*)) = size;
}

static void* Arena_getNextBlock(const Arena* const arena)
{
    return *(void**)arena->block;
}

static void Arena_setNextBlock(Arena* const arena, void* const block)
{
    *(void**)arena->block = block;
}

static void* Arena_alignPtr(void* const ptr)
{
    return (void*)(((uintptr_t)ptr + 7) & ~7);
}

constexpr size_t ARENA_HEADER_SIZE = sizeof(void*) + sizeof(size_t);

Arena Arena_new(void)
{
    void* const memory = calloc(ARENA_INITIAL_SIZE, 1);
    if (memory == nullptr)
    {
        perror("Out of Memory");
        exit(EXIT_FAILURE);
    }
    Arena arena = {
        .head = memory,
        .block = memory,
        .block_offset = ARENA_HEADER_SIZE,
    };
    Arena_setBlockSize(&arena, ARENA_INITIAL_SIZE);
    return arena;
}

void Arena_free(Arena* const arena)
{
    void* block = arena->head;
    while (block)
    {
        void* const next = *(void**)block;
        free(block);
        block = next;
    }
    arena->head = nullptr;
    arena->block = nullptr;
    arena->block_offset = 0;
}

void Arena_clear(Arena* const arena)
{
    arena->block = arena->head;
    arena->block_offset = ARENA_HEADER_SIZE;
    memset(arena->block + ARENA_HEADER_SIZE, 0,
           ARENA_INITIAL_SIZE - ARENA_HEADER_SIZE);
}

void* Arena_alloc(Arena* const arena, const size_t size)
{
    // Normal routine, allocate memory right away.
    void* const aligned_ptr =
        Arena_alignPtr(arena->block + arena->block_offset);
    arena->block_offset = aligned_ptr + size - arena->block;
    const size_t block_size = Arena_getBlockSize(arena);
    if (arena->block_offset <= block_size)
    {
        return (void*)aligned_ptr;
    }
    // The current block runs out of memory, but it's not the last block.
    void* const next_block = Arena_getNextBlock(arena);
    if (next_block != nullptr)
    {
        arena->block = next_block;
        arena->block_offset = ARENA_HEADER_SIZE;
        memset(arena->block + ARENA_HEADER_SIZE, 0,
               Arena_getBlockSize(arena) - ARENA_HEADER_SIZE);
        return Arena_alloc(arena, size);
    }
    // It is the last block, allocate a new block.
    size_t new_block_size = block_size * ARENA_GROWTH_FACTOR;
    if (new_block_size > ARENA_GROWTH_CAP)
    {
        new_block_size = ARENA_GROWTH_CAP;
    }
    if (size + ARENA_HEADER_SIZE > new_block_size)
    {
        new_block_size = size + ARENA_HEADER_SIZE;
    }
    printf("Allocating a new block with size %zu bytes\n", new_block_size);
    void* const new_block = calloc(new_block_size, 1);
    if (new_block == nullptr)
    {
        perror("Out of Memory");
        exit(EXIT_FAILURE);
    }
    Arena_setNextBlock(arena, new_block);
    arena->block = new_block;
    Arena_setNextBlock(arena, nullptr);
    Arena_setBlockSize(arena, new_block_size);
    arena->block_offset = size + ARENA_HEADER_SIZE;
    return new_block + ARENA_HEADER_SIZE;
}

ArenaInfo Arena_getInfo(const Arena* const arena)
{
    const void* block = arena->head;
    size_t size = 0;
    size_t used = 0;
    size_t block_count = 0;
    while (block)
    {
        if (arena->block == block)
        {
            used = size + arena->block_offset;
        }
        size += *(size_t*)(block + sizeof(void*));
        block = *(void**)block;
        ++block_count;
    }
    return (ArenaInfo){
        .size = size,
        .used = used,
        .block_count = block_count,
    };
}
