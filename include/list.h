#pragma once

#include <stddef.h>

#include "arena.h"
#include "array.h"
#include "config.h"

/**
 * @struct List
 * @brief A dynamic array of gsize_t.
 */
typedef struct List
{
    gsize_t* data;
    size_t size;
    size_t cap;
} List;

/**
 * @brief Creates a new List.
 *
 * @param arena The arena allocator.
 * @param cap The initial capacity.
 * @return The created List.
 */
[[nodiscard]] List List_new(Arena* arena, size_t cap);

/**
 * @brief Adds an element to the list.
 *
 * @param list The list object.
 * @param arena The arena allocator.
 * @param data The element to add.
 */
void List_add(List* list, Arena* arena, gsize_t data);

/**
 * @brief Pops an element from the list.
 *
 * @param list The list object.
 * @return The popped element.
 */
gsize_t List_pop(List* list);

/**
 * @brief Converts a List to an Array.
 *
 * @param list The list object.
 * @param arena The arena allocator.
 * @return The created Array.
 */
Array List_toArray(const List* list, Arena* arena);
