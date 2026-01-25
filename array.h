#pragma once

#include <stddef.h>

#include "arena.h"
#include "config.h"

/**
 * @class Array
 * @brief A fix-sized array of gsize_t.
 *
 * Members can be removed but not added.
 */
typedef struct Array
{
    gsize_t* numbers;
    size_t size;
} Array;

/**
 * @brief Creates a new array.
 *
 * @param arena The arena allocator.
 * @param size The size of the array.
 * @return The created Array.
 */
Array Array_new(Arena* arena, size_t size);

/**
 * @brief Removes one element by index.
 *
 * @param array The array to remove from.
 * @param index The index of the element.
 *
 * The element is removed in a very fast way.
 * The last element is copied to the index location,
 * and the array size is decreased by one.
 *
 * Panics in debug build if index is out of range.
 */
void Array_removeByIndex(Array* array, size_t index);

/**
 * @brief Removes one element by value.
 *
 * @param array The array to remove from.
 * @param value The value to be removed.
 *
 * Panics in debug build if value doesn't exist.
 */
void Array_removeByValue(Array* array, gsize_t value);
