#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "matrix.h"
#include "result.h"

/**
 * @struct Pixel
 * @brief Represents a pixel in an image.
 */
typedef struct Pixel
{
    uint8_t b, g, r, a;
} Pixel;

/**
 * @struct Image
 * @brief Represents an image.
 */
typedef struct Image
{
    size_t width, height;
    Pixel* pixels;
} Image;

/**
 * @brief Creates a new Image.
 *
 * @param arena The arena allocator.
 * @param width The width of the image.
 * @param height The height of the image.
 * @return The created Image.
 */
[[nodiscard]] Image Image_new(Arena* arena, size_t width, size_t height);

RESULT_DEFINE(Image) ImageReadResult;

/**
 * @brief Loads an Image from a file.
 *
 * @param arena The arena allocator.
 * @param file The file to read from.
 * @return The loaded Image or an error.
 */
[[nodiscard]] ImageReadResult Image_load(Arena* arena, FILE* file);

/**
 * @brief Saves an Image to a file.
 *
 * @param image The image to save.
 * @param file The file to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status Image_dump(const Image* image, FILE* file);

/**
 * @brief Sets the pixel at (x, y).
 *
 * @param image The image object.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 * @param pixel The pixel value.
 */
void Image_set(Image* image, size_t x, size_t y, Pixel pixel);

/**
 * @brief Gets the pixel at (x, y).
 *
 * @param image The image object.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 * @return The pixel value.
 */
[[nodiscard]] Pixel Image_get(const Image* image, size_t x, size_t y);

/**
 * @brief Converts an image to an adjacency matrix.
 *
 * @param arena The arena allocator.
 * @param image The image object.
 * @param n The size of the matrix.
 * @return The adjacency matrix.
 */
[[nodiscard]] Matrix Image_toMatrix(Arena* arena, const Image* image,
                                    gsize_t n);
