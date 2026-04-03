#pragma once

#include "bitmap.h"
#include "config.h"
#include "graph.h"
#include "result.h"

/**
 * @struct Matrix
 * @brief Represents an adjacency matrix of a graph.
 */
typedef struct Matrix
{
    BitMap data;
    gsize_t size;
} Matrix;

/**
 * @brief Creates a new Matrix.
 *
 * @param arena The arena allocator.
 * @param size The size of the matrix.
 * @return The created Matrix.
 */
[[nodiscard]] Matrix Matrix_new(Arena* arena, gsize_t size);

RESULT_DEFINE(Matrix) MatrixReadResult;

/**
 * @brief Loads a Matrix from a file.
 *
 * @param arena The arena allocator.
 * @param file The file to read from.
 * @return The loaded Matrix or an error.
 */
[[nodiscard]] MatrixReadResult Matrix_load(Arena* arena, FILE* file);

/**
 * @brief Converts an adjacency matrix to a graph.
 *
 * @param matrix The matrix object.
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @return The created Graph.
 */
[[nodiscard]] Graph Matrix_toGraph(const Matrix* matrix, Arena* perm_arena,
                                   Arena* temp_arena);

/**
 * @brief Gets the value at (x, y).
 *
 * @param matrix The matrix object.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 * @return Whether there is an arc from x to y.
 */
[[nodiscard]] bool Matrix_get(const Matrix* matrix, gsize_t x, gsize_t y);

/**
 * @brief Sets the value at (x, y) to true.
 *
 * @param matrix The matrix object.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 */
void Matrix_set(Matrix* matrix, gsize_t x, gsize_t y);

/**
 * @brief Sets the value at (x, y) to false.
 *
 * @param matrix The matrix object.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 */
void Matrix_unset(Matrix* matrix, gsize_t x, gsize_t y);
