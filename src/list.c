#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "array.h"
#include "config.h"
#include "list.h"

List List_new(Arena* const arena, const size_t cap)
{
#ifdef DEBUG
    if (cap == 0)
    {
        perror("List cap cannot be 0");
        exit(EXIT_FAILURE);
    }
#endif
    return (List){.numbers = Arena_alloc(arena, sizeof(gsize_t) * cap),
                  .size = 0,
                  .cap = cap};
}

void List_add(List* const list, Arena* const arena, const gsize_t number)
{
    if (list->size < list->cap)
    {
        goto assign;
    }
    list->cap *= 2;
    gsize_t* const memory = Arena_alloc(arena, sizeof(gsize_t) * list->cap);
    memcpy(memory, list->numbers, sizeof(gsize_t) * list->size);
    list->numbers = memory;

assign:
    list->numbers[list->size++] = number;
}

gsize_t List_pop(List* const list)
{
#ifdef DEBUG
    if (list->size == 0)
    {
        perror("Popping from an empty list");
        exit(EXIT_FAILURE);
    }
#endif
    return list->numbers[--list->size];
}

void List_clear(List* const list) { list->size = 0; }

Array List_toArray(const List* const list, Arena* const arena)
{
    const Array array = Array_new(arena, list->size);
    memcpy(array.numbers, list->numbers, sizeof(gsize_t) * list->size);
    return array;
}
