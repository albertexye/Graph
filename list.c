#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "list.h"

List List_new(Arena* const arena, const size_t cap)
{
    assert(cap > 0 && "List cap can't be 0");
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
    assert(list->size > 0 && "Poping from an empty list");
    return list->numbers[--list->size];
}

void List_clear(List* const list) { list->size = 0; }
