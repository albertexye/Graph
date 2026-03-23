#pragma once

#include "bitmap.h"
#include "config.h"
#include "graph.h"
#include "result.h"

typedef struct Matrix
{
    BitMap data;
    gsize_t size;
} Matrix;

[[nodiscard]] Matrix Matrix_new(Arena* arena, gsize_t size);

RESULT_DEFINE(Matrix) MatrixReadResult;

[[nodiscard]] MatrixReadResult Matrix_load(Arena* arena, FILE* file);

[[nodiscard]] Graph Matrix_toGraph(const Matrix* matrix, Arena* perm_arena,
                                   Arena* temp_arena);

[[nodiscard]] bool Matrix_get(const Matrix* matrix, gsize_t x, gsize_t y);

void Matrix_set(Matrix* matrix, gsize_t x, gsize_t y);

void Matrix_unset(Matrix* matrix, gsize_t x, gsize_t y);
