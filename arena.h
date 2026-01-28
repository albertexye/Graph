#pragma once

#include <stddef.h>

/**
 * @brief Byte alignment of allocated memory.
 * This helps improve performance when fetching integers from memory.
 * Must be a power of 2.
 *
 * In this case, a 32-byte alignment allows potential AVX2 optimizations.
 */
constexpr size_t ARENA_ALIGNMENT = 32;

/**
 * @class Arena
 * @brief Arena allocator for better performance.
 *
 * The arena allocator requests a large chunk of memory from the system and
 * allocates that memory to other things. This is more efficient than @ref
 * malloc().
 */
typedef struct Arena
{
    /**
     * @brief The memory it holds.
     */
    void* memory;
    /**
     * @brief The next unaligned allocation position.
     */
    void* position;
#ifdef DEBUG
    /**
     * @brief The size of the memory.
     * It's not useful unless we need to check if we are allocating more than
     * what we have. This issue can be resolved when debugging. For the best
     * performance, this information is not included in release build.
     */
    size_t size;
#endif
} Arena;

/**
 * @brief Creates a new arena allocator.
 *
 * The allocator will call calloc to allocate @p size bytes upon creation.
 *
 * Will crash in debug build when the system fails to allocate memory. Hope for
 * the best in release build.
 *
 * @param size The size of the allocator. Must be a multiple of ARENA_ALIGNMENT.
 * @return The created arena allocator.
 */
Arena Arena_new(size_t size);

/**
 * @brief Releases the memory the allocator holds.
 *
 * Memory allocated by the allocator will become invalid after release.
 *
 * @param arena The arena allocator to free.
 */
void Arena_free(Arena* arena);

/**
 * @brief Allocates memory from the arena allocator.
 *
 * The returned pointer is guaranteed to be @link ARENA_ALIGNMENT
 * ARENA_ALIGNMENT @endlink bytes aligned. The returned memory is guaranteed to
 * be zeroed.
 *
 * Will crash in debug build when there's no enough memory to allocate. Hope for
 * the best in release build.
 *
 * @param arena The arena allocator.
 * @param size The size requested.
 * @return The allocated memory.
 */
void* Arena_alloc(Arena* arena, size_t size);
