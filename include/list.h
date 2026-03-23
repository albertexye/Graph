#pragma once

#include <stddef.h>

#include "arena.h"
#include "config.h"

typedef struct List
{
    gsize_t* data;
    size_t size;
    size_t cap;
} List;

[[nodiscard]] List List_new(Arena* arena, size_t cap);

void List_add(List* list, Arena* arena, gsize_t data);

gsize_t List_pop(List* list);
