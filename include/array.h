#pragma once

#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "result.h"

typedef struct Array
{
    gsize_t* data;
    gsize_t size;
} Array;

[[nodiscard]] Array Array_new(Arena* arena, gsize_t size);

[[nodiscard]] Status Array_dump(const Array* array, FILE* file);

RESULT_DEFINE(Array) ArrayLoadResult;

[[nodiscard]] ArrayLoadResult Array_load(Arena* arena, FILE* file);
