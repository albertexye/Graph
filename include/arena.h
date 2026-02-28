#pragma once

#include <stddef.h>

/**
 * @class Arena
 * @brief Arena allocator for better performance.
 *
 * The arena allocator requests a large chunk of memory from the system and
 * allocates that memory to other data structures. This is more efficient than
 * @ref malloc().
 */
typedef struct Arena
{
    void* head;
    void* block;
    size_t block_offset;
} Arena;

typedef struct ArenaInfo
{
    size_t size;
    size_t used;
    size_t block_count;
} ArenaInfo;

/**
 * @brief Creates a new arena allocator.
 *
 * The allocator will call calloc to allocate @p size bytes upon creation.
 *
 * @return The created arena allocator.
 */
Arena Arena_new(void);

/**
 * @brief Releases the memory the allocator holds.
 *
 * Memory allocated by the allocator will become invalid after release.
 *
 * @param arena The arena allocator to free.
 */
void Arena_free(Arena* arena);

/**
 * @brief Clears the arena allocator without releasing the memory.
 *
 * @param arena The arena allocator to clear.
 */
void Arena_clear(Arena* arena);

/**
 * @brief Allocates memory from the arena allocator.
 *
 * The returned pointer is guaranteed to be @link ARENA_ALIGNMENT
 * ARENA_ALIGNMENT @endlink bytes aligned. The returned memory is guaranteed to
 * be zeroed.
 *
 * @param arena The arena allocator.
 * @param size The size requested.
 * @return The allocated memory.
 */
void* Arena_alloc(Arena* arena, size_t size);

#define ARENA_ALLOC(arena, T, n) (T*)Arena_alloc((arena), sizeof(T) * (n))

ArenaInfo Arena_getInfo(const Arena* arena);
