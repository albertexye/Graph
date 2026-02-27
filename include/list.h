#pragma once

#include <stddef.h>

#include "arena.h"
#include "array.h"
#include "config.h"

/**
 * @class List
 * @brief A list of gsize_t that can grow.
 */
typedef struct List
{
    gsize_t* numbers;
    size_t size; // The size of the list.
    size_t cap;  // The capacity of the list.
} List;

/**
 * @brief Creates a new list with capacity.
 *
 * @param arena The arena allocator.
 * @param cap The initial capacity of the list. Must be greater than 0.
 * @return The created List.
 */
List List_new(Arena* arena, size_t cap);

/**
 * @brief Adds an element to the list.
 *
 * @param list The list object.
 * @param arena The arena allocator.
 * @param number The number to add.
 *
 * The list will grow if needed.
 */
void List_add(List* list, Arena* arena, gsize_t number);

/**
 * @brief Removes the last element of the list and returns its value.
 *
 * @param list The list object.
 * @return The popped element.
 */
gsize_t List_pop(List* list);

/**
 * @brief Clears the list without clearing its internal buffer.
 *
 * @param list The list object.
 */
void List_clear(List* list);

/**
 * @brief Converts a List to an Array by allocating new memory.
 *
 * @param list The list to convert.
 * @param arena The arena allocator.
 * @return The array that has the same data as the list.
 */
Array List_toArray(const List* list, Arena* arena);
