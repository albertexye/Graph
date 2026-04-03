#pragma once

#include <stdint.h>
#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "result.h"

/**
 * @class BitMap
 * @brief Stores a list of boolean values in a bitmap.
 */
typedef struct BitMap
{
    uint8_t* data;
    /**
     * @brief The number of boolean values the bitmap can store.
     */
    ssize_t size;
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
[[nodiscard]] BitMap BitMap_new(Arena* arena, ssize_t size);

/**
 * @brief Gets the value at index.
 *
 * @param bitmap The bitmap object.
 * @param index The index of the boolean value to get.
 * @return The value of the boolean value.
 */
[[nodiscard]] bool BitMap_get(const BitMap* bitmap, ssize_t index);

/**
 * @brief Sets the value at index to true.
 *
 * @param bitmap The bitmap object.
 * @param index The index of the element.
 */
void BitMap_set(BitMap* bitmap, ssize_t index);

/**
 * @brief Sets the value at index to false.
 *
 * @param bitmap The bitmap object.
 * @param index The index of the element.
 */
void BitMap_unset(BitMap* bitmap, ssize_t index);

/**
 * @brief Saves a BitMap to a file.
 *
 * @param bitmap The bitmap to save.
 * @param file The file to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status BitMap_dump(const BitMap* bitmap, FILE* file);

RESULT_DEFINE(BitMap) BitMapLoadResult;

/**
 * @brief Loads a BitMap from a file.
 *
 * @param arena The arena allocator.
 * @param file The file to read from.
 * @return The loaded BitMap or an error.
 */
[[nodiscard]] BitMapLoadResult BitMap_load(Arena* arena, FILE* file);

/**
 * @brief Sets all bits of a BitMap to 0.
 *
 * @param bitmap The bitmap to clear.
 */
void BitMap_clear(BitMap* bitmap);
