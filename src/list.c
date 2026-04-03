#include <assert.h>
#include <string.h>

#include "list.h"

List List_new(Arena* const arena, const size_t cap)
{
    assert(cap != 0);
    return (List){
        .data = ARENA_ALLOC(arena, gsize_t, cap),
        .size = 0,
        .cap = cap,
    };
}

void List_add(List* const list, Arena* const arena, const gsize_t data)
{
    if (list->size < list->cap)
    {
        goto assign;
    }
    list->cap = list->cap + (list->cap + 1) / 2; /* growth factor: 1.5 */
    gsize_t* const memory = ARENA_ALLOC(arena, gsize_t, list->cap);
    memcpy(memory, list->data, sizeof(gsize_t) * list->size);
    list->data = memory;
assign:
    list->data[list->size++] = data;
}

gsize_t List_pop(List* const list)
{
    assert(list->size != 0);
    return list->data[--list->size];
}

Array List_toArray(const List* const list, Arena* const arena)
{
    Array array = Array_new(arena, list->size);
    memcpy(array.data, list->data, list->size * sizeof(gsize_t));
    return array;
}
