#pragma once

#include <stddef.h>
#include <stdint.h>

#include "arena.h"
#include "config.h"

/**
 * @class BitMap
 * @brief Stores a list of boolean values in a bitmap.
 */
typedef struct BitMap
{
    uint8_t* data;
#if BITMAP_BOUNDS_CHECKING
    /**
     * @brief The number of boolean values the bitmap can store.
     */
    size_t size;
#endif
} BitMap;

/**
 * @brief Creates a new BitMap.
 *
 * @param arena The arena allocator.
 * @param size The number of boolean values to store.
 * @return The created BitMap.
 *
 * The allocated memory will be `size / 8` rounded up to a multiple of 8.
 */
BitMap BitMap_new(Arena* arena, size_t size);

/**
 * @brief Gets the value at index.
 *
 * @param bitmap The bitmap object.
 * @param index The index of the boolean value to get.
 * @return The value of the boolean value.
 */
bool BitMap_get(const BitMap* bitmap, size_t index);

/**
 * @brief Sets the value at index to true.
 *
 * @param bitmap The bitmap object.
 * @param index The index of the element.
 */
void BitMap_set(BitMap* bitmap, size_t index);

/**
 * @brief Sets the value at index to false.
 *
 * @param bitmap The bitmap object.
 * @param index The index of the element.
 */
void BitMap_unset(BitMap* bitmap, size_t index);
