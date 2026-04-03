#include "matrix.h"
#include "arena.h"
#include "bitmap.h"
#include "file.h"
#include "result.h"

Matrix Matrix_new(Arena* const arena, const gsize_t size)
{
    const Matrix matrix = {
        .data = BitMap_new(arena, (size_t)size * (size_t)size),
        .size = size,
    };
    return matrix;
}

RESULT_DEFINE(gsize_t) MatrixReadSizeResult;

/**
 * @brief Reads the size of a matrix from a text file.
 *
 * @param file The file to read from.
 * @return The size of the matrix or an error.
 */
static MatrixReadSizeResult Matrix_readSize(FILE* const file)
{
    gsize_t size = 0;
    while (true)
    {
        FGETC(file, c, error);
        if (c == '\n')
        {
            break;
        }
        ++size;
    }
    FSEEK(file, 0, SEEK_SET, error);
    return (MatrixReadSizeResult)RESULT_OK(size);
error:
    return (MatrixReadSizeResult)RESULT_ERROR("failed to read matrix file");
}

MatrixReadResult Matrix_load(Arena* const arena, FILE* const file)
{
    const auto size_result = Matrix_readSize(file);
    if (!size_result.success)
    {
        return (MatrixReadResult)RESULT_CONVERT(size_result);
    }
    const gsize_t n = size_result.value.data;
    BitMap data = BitMap_new(arena, n * n);
    ssize_t flat = 0;
    for (size_t i = 0; i < n - 1; ++i)
    {
        for (size_t j = 0; j < n; ++j)
        {
            FGETC(file, c, file_error);
            if (c == '1')
            {
                BitMap_set(&data, flat);
            }
            else if (c != '0')
            {
                goto format_error;
            }
            ++flat;
        }
        FGETC(file, c, file_error);
        if (c != '\n')
        {
            goto format_error;
        }
    }
    for (size_t j = 0; j < n; ++j)
    {
        FGETC(file, c, file_error);
        if (c == '1')
        {
            BitMap_set(&data, flat);
        }
        else if (c != '0')
        {
            goto format_error;
        }
        ++flat;
    }
    Matrix matrix = {.data = data, .size = n};
    return (MatrixReadResult)RESULT_OK(matrix);
file_error:
    return (MatrixReadResult)RESULT_ERROR("failed to read matrix file");
format_error:
    return (MatrixReadResult)RESULT_ERROR("invalid matrix file");
}

bool Matrix_get(const Matrix* const matrix, const gsize_t x, const gsize_t y)
{
    return BitMap_get(&matrix->data, y * matrix->size + x);
}

void Matrix_set(Matrix* const matrix, const gsize_t x, const gsize_t y)
{
    BitMap_set(&matrix->data, y * matrix->size + x);
}

void Matrix_unset(Matrix* const matrix, const gsize_t x, const gsize_t y)
{
    BitMap_unset(&matrix->data, y * matrix->size + x);
}

Graph Matrix_toGraph(const Matrix* const matrix, Arena* const perm_arena,
                     Arena* const temp_arena)
{
    gsize_t* const vertex_sizes =
        ARENA_ALLOC(temp_arena, gsize_t, matrix->size);
    for (size_t i = 0; i < matrix->size; ++i)
    {
        for (size_t j = 0; j < matrix->size; ++j)
        {
            vertex_sizes[i] += Matrix_get(matrix, j, i);
        }
    }
    Array* const vertices = ARENA_ALLOC(perm_arena, Array, matrix->size);
    for (size_t i = 0; i < matrix->size; ++i)
    {
        vertices[i] = Array_new(perm_arena, vertex_sizes[i]);
    }
    for (size_t i = 0; i < matrix->size; ++i)
    {
        for (size_t j = 0; j < matrix->size; ++j)
        {
            const bool value = Matrix_get(matrix, j, i);
            if (value)
            {
                --vertex_sizes[i];
                vertices[i].data[vertex_sizes[i]] = (gsize_t)j;
            }
        }
    }
    const Graph graph = {
        .vertices = vertices,
        .vertex_count = matrix->size,
    };
    return graph;
}
