#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "matrix.h"
#include "result.h"

typedef struct Pixel
{
    uint8_t b, g, r, a;
} Pixel;

typedef struct Image
{
    size_t width, height;
    Pixel* pixels;
} Image;

[[nodiscard]] Image Image_new(Arena* arena, size_t width, size_t height);

RESULT_DEFINE(Image) ImageReadResult;

[[nodiscard]] ImageReadResult Image_load(Arena* arena, FILE* file);

[[nodiscard]] Status Image_dump(const Image* image, FILE* file);

void Image_set(Image* image, size_t x, size_t y, Pixel pixel);

[[nodiscard]] Pixel Image_get(const Image* image, size_t x, size_t y);

[[nodiscard]] Matrix Image_toMatrix(Arena* arena, const Image* image,
                                    gsize_t n);
