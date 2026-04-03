#pragma once

#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "result.h"

/**
 * @class Array
 * @brief A fixed-size array of gsize_t.
 */
typedef struct Array
{
    gsize_t* data;
    gsize_t size;
} Array;

/**
 * @brief Creates a new Array.
 *
 * @param arena The arena allocator.
 * @param size The size of the array.
 * @return The created Array.
 */
[[nodiscard]] Array Array_new(Arena* arena, gsize_t size);

/**
 * @brief Saves an Array to a file.
 *
 * @param array The array to save.
 * @param file The file to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status Array_dump(const Array* array, FILE* file);

RESULT_DEFINE(Array) ArrayLoadResult;

/**
 * @brief Loads an Array from a file.
 *
 * @param arena The arena allocator.
 * @param file The file to read from.
 * @return The loaded Array or an error.
 */
[[nodiscard]] ArrayLoadResult Array_load(Arena* arena, FILE* file);
