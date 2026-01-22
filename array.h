#pragma once

#include <stddef.h>

#include "arena.h"
#include "config.h"

typedef struct Array
{
    gsize_t* numbers;
    size_t size;
} Array;

Array Array_new(Arena* arena, size_t size);

void Array_removeByIndex(Array* array, size_t index);

void Array_removeByValue(Array* array, gsize_t value);
